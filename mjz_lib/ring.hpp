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

#ifndef MJZ_SRC_ring_base_FILE_
#define MJZ_SRC_ring_base_FILE_
#include "versions.hpp"

MJZ_EXPORT
//
namespace mjz {
template <version_t version_v> class basic_index_ring_t {
public:
  uintlen_t capacity{};
  uintlen_t head{};
  uintlen_t tail{};

  MJZ_CX_FN bool has_invariant() const noexcept {
    return (head <= tail && tail <= head + capacity && tail < 2 * capacity) ||
           !(capacity || head || tail);
  };
  MJZ_CX_FN uintlen_t size() const noexcept {
    invariant();
    return tail - head;
  }
  MJZ_CX_FN bool is_empty() const noexcept {
    invariant();
    return !size();
  }
  MJZ_CX_FN bool is_full() const noexcept {
    invariant();
    return size() == capacity;
  }

  MJZ_CX_FN bool in_range(uintlen_t i) const noexcept {
    invariant();
    i = index(i);
    return (head <= i && i < tail) ||
           (head <= i + capacity && i + capacity < tail);
  };

  MJZ_CX_FN uintlen_t index(uintlen_t i) const noexcept {
    invariant();
    asserts(i < 2 * capacity);
    return i < capacity ? i : i - capacity;
  }

  MJZ_CX_FN void invariant() const noexcept { asserts(has_invariant()); }
  MJZ_CX_FN void normalize() noexcept {
    invariant();
    if (head < capacity)
      return;
    head -= capacity;
    tail -= capacity;
    invariant();
  }

  MJZ_CX_FN uintlen_t front() const noexcept {
    if (is_empty())
      return uintlen_t(-1);
    return index(head);
  }

  MJZ_CX_FN uintlen_t back() const noexcept {
    if (is_empty())
      return uintlen_t(-1);
    return index(index(tail) + capacity - 1);
  }

  MJZ_CX_FN uintlen_t enqueue() noexcept {
    if (is_full())
      return uintlen_t(-1);
    ++tail;
    normalize();
    return back();
  }

  MJZ_CX_FN uintlen_t dequeue() noexcept {
    if (is_empty())
      return uintlen_t(-1);
    const uintlen_t i = front();
    ++head;
    normalize();
    return i;
  }

  void clear() noexcept {
    invariant();
    head = tail;
    normalize();
  }
};
};     // namespace mjz
#endif // MJZ_SRC_ring_base_FILE_