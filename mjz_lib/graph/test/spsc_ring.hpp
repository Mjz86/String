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
// the lock-free single-producer single-consumer bounded ring ( the
// a80cb75 stdin-pump ask + the 7a647fc ruling : the impl lives in
// graph/test , NOT in the main-born ring.hpp -- the author is
// cautious about main-branch atomic seats ) . the producer owns
// tail_ , the consumer owns head_ , the release/acquire pair
// publishes the slot write before the counter move ; the seats are
// approximations under concurrency , exact on a quiescent ring .
// the suite gate : ring_test.hpp ( the quiescent + bulk + the
// live-thread fifo oracle , the tsan ride ) + the s97 fuzz round .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_spsc_ring_FILE_
#define MJZ_SRC_GRAPH_TEST_spsc_ring_FILE_

#include "../../versions.hpp"

#include <atomic>

namespace mjz {

template <version_t version_v = version_t{}, uintlen_t capacity_v = 16 * 1024,
          class unit_t = unsigned char>
class basic_atomic_spsc_ring_t {
  static_assert(capacity_v != 0, "the spsc ring needs a nonzero capacity");
  static_assert(std::is_trivially_copyable_v<unit_t>,
                "the spsc ring copies units through trivial bytes");

public:
  MJZ_MCONSTANT(uintlen_t) capacity = capacity_v;
  MJZ_MCONSTANT(uintlen_t) max_capacity = uintlen_t(-1) / 4;

  basic_atomic_spsc_ring_t() noexcept = default;
  basic_atomic_spsc_ring_t(const basic_atomic_spsc_ring_t &) = delete;
  basic_atomic_spsc_ring_t &
  operator=(const basic_atomic_spsc_ring_t &) = delete;

  uintlen_t size() const noexcept {
    return tail_.load(std::memory_order_relaxed) -
           head_.load(std::memory_order_relaxed);
  }
  bool is_empty() const noexcept { return !size(); }
  bool is_full() const noexcept { return size() == capacity_v; }
  bool has_invariant() const noexcept {
    return head_.load(std::memory_order_relaxed) <=
           tail_.load(std::memory_order_relaxed);
  }

  bool try_push(const unit_t unit) noexcept {
    const uintlen_t tail = tail_.load(std::memory_order_relaxed);
    if (capacity_v <= tail - head_.load(std::memory_order_acquire))
      return false;
    slots_[tail % capacity_v] = unit;
    tail_.store(tail + 1, std::memory_order_release);
    return true;
  }

  bool try_pop(unit_t &unit) noexcept {
    const uintlen_t head = head_.load(std::memory_order_relaxed);
    if (head == tail_.load(std::memory_order_acquire))
      return false;
    unit = slots_[head % capacity_v];
    head_.store(head + 1, std::memory_order_release);
    return true;
  }

  uintlen_t push(const unit_t *src, uintlen_t n) noexcept {
    const uintlen_t tail = tail_.load(std::memory_order_relaxed);
    const uintlen_t room =
        capacity_v - (tail - head_.load(std::memory_order_acquire));
    if (room < n)
      n = room;
    for (uintlen_t i{}; i < n; ++i)
      slots_[(tail + i) % capacity_v] = src[i];
    tail_.store(tail + n, std::memory_order_release);
    return n;
  }

  uintlen_t pop(unit_t *dst, uintlen_t n) noexcept {
    const uintlen_t head = head_.load(std::memory_order_relaxed);
    const uintlen_t held = tail_.load(std::memory_order_acquire) - head;
    if (held < n)
      n = held;
    for (uintlen_t i{}; i < n; ++i)
      dst[i] = slots_[(head + i) % capacity_v];
    head_.store(head + n, std::memory_order_release);
    return n;
  }

private:
  alignas(64) std::atomic<uintlen_t> head_{};
  alignas(64) std::atomic<uintlen_t> tail_{};
  alignas(64) unit_t slots_[capacity_v]{};
};
static_assert(sizeof(basic_atomic_spsc_ring_t<>) == 64 + 64 + 16 * 1024);

} // namespace mjz

#endif // MJZ_SRC_GRAPH_TEST_spsc_ring_FILE_
