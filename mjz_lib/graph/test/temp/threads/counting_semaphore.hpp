/*MIT License

Copyright (c) 2025 Mjz86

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

#include "base.hpp"

#ifndef MJZ_THREADS_counting_semaphore_LIB_HPP_FILE_
#define MJZ_THREADS_counting_semaphore_LIB_HPP_FILE_
MJZ_EXPORT namespace mjz::threads_ns {
  template <intlen_t Least_max_value> class cx_counting_semaphore {
    MJZ_NO_CPY(cx_counting_semaphore);
    MJZ_MCONSTANT(restricted_argument_t<[](intlen_t v) { return v >= 0; }>)
    check_arg_{Least_max_value};
    using counter_t =
        int_with_max_of_t<(Least_max_value < 0) ? uintlen_t(-Least_max_value)
                                                : uintlen_t(Least_max_value)>;
    MJZ_CX_FN counter_t set_counter(const counter_t Desired) noexcept {
      asserts(Least_max_value >= ((Desired < 0) ? -Desired : Desired));
      return Counter = Desired;
    }
    MJZ_CX_ND_FN counter_t get_counter() const noexcept { return Counter; }

  public:
    MJZ_CX_ND_FN static counter_t(max)() noexcept { return Least_max_value; }

    MJZ_CX_ND_FN explicit cx_counting_semaphore(
        const counter_t Desired) noexcept
        : Counter(set_counter(Desired)) {}

    MJZ_CX_FN ~cx_counting_semaphore() noexcept {
      asserts(!(0 < get_counter()),
              "counter is positive , something is not right");
      asserts(!(get_counter() < 0),
              "counter is negative , something is not right");
    }
    MJZ_CX_FN void release(counter_t Update = 1) noexcept {
      set_counter(get_counter() + Update);
    }

    MJZ_CX_FN void acquire() noexcept {
      asserts(0 < get_counter(), " we cant wait till this gets positive");
      set_counter(get_counter() - 1);
    }

    MJZ_CX_ND_FN success_t try_acquire() noexcept {
      if (0 >= get_counter()) {
        return false;
      }
      set_counter(get_counter() - 1);
      return true;
    }

    MJZ_CX_ND_FN success_t try_acquire_for(auto &&) noexcept {
      return try_acquire();
    }

    MJZ_CX_ND_FN success_t try_acquire_until(auto &&) noexcept {
      return try_acquire();
    }

  private:
    counter_t Counter;
  };
  template <intlen_t Least_max_value> class counting_semaphore {
    MJZ_NO_CPY(counting_semaphore);
    MJZ_MCONSTANT(restricted_argument_t<[](intlen_t v) { return v >= 0; }>)
    check_arg_{Least_max_value};
    using counter_t =
        int_with_max_of_t<(Least_max_value < 0) ? uintlen_t(-Least_max_value)
                                                : uintlen_t(Least_max_value)>;
    MJZ_CX_ND_FN success_t cx_set_counter(const counter_t Desired) noexcept {
      if (Least_max_value < ((Desired < 0) ? -Desired : Desired)) {
        return false;
      }
      struct A {
        char buf[sizeof(counter_t)];
      } a{std::bit_cast<A>(Desired)};
      mjz::memcpy(m.buffer, a.buf, sizeof(a));
      return true;
    }
    MJZ_CX_ND_FN counter_t cx_get_counter() const noexcept {
      struct A {
        char buf[sizeof(counter_t)];
      } a{};
      mjz::memcpy(a.buf, m.buffer, sizeof(a));
      return std::bit_cast<counter_t>(a);
    }

  public:
    MJZ_CX_ND_FN static counter_t(max)() noexcept { return Least_max_value; }

    MJZ_CX_ND_FN explicit counting_semaphore(const counter_t Desired) noexcept
        : m(Desired) {
      MJZ_IF_CONSTEVAL { asserts(cx_set_counter(Desired)); }
    }

    MJZ_CX_FN ~counting_semaphore() noexcept {
      MJZ_IFN_CONSTEVAL { return; }
      asserts(!(0 < cx_get_counter()),
              "counter is positive , something is not right");
      asserts(!(cx_get_counter() < 0),
              "counter is negative , something is not right");
    }
    MJZ_CX_ND_FN success_t release(counter_t Update = 1) noexcept {
      MJZ_IF_CONSTEVAL { return cx_set_counter(cx_get_counter() + Update); }
      return MJZ_NOEXCEPT { m.get_ref().release(Update); };
    }
    MJZ_CX_ND_FN success_t acquire() noexcept {
      MJZ_IF_CONSTEVAL {
        if (0 >= cx_get_counter()) {
          return false;
        }
        return cx_set_counter(cx_get_counter() - 1);
      }
      return MJZ_NOEXCEPT { m.get_ref().acquire(); };
    }

    MJZ_CX_ND_FN success_t try_acquire() noexcept {
      MJZ_IF_CONSTEVAL {
        if (0 >= cx_get_counter()) {
          return false;
        }
        return cx_set_counter(cx_get_counter() - 1);
      }
      return m.get_ref().try_acquire();
    }

    MJZ_CX_ND_FN success_t try_acquire_for(auto &&obj) noexcept {
      MJZ_IF_CONSTEVAL { return try_acquire(); }
      return MJZ_NOEXCEPT {
        m.get_ref().try_acquire_for(std::forward<decltype(obj)>(obj));
      };
    }

    MJZ_CX_ND_FN success_t try_acquire_until(auto &&obj) noexcept {
      MJZ_IF_CONSTEVAL { return try_acquire(); }
      return MJZ_NOEXCEPT {
        m.get_ref().try_acquire_until(std::forward<decltype(obj)>(obj));
      };
    }

  private:
    better_runtime_only_union_mimic_t<std::counting_semaphore<Least_max_value>>
        m;
  };
}; // namespace mjz::threads_ns
#endif // MJZ_THREADS_counting_semaphore_LIB_HPP_FILE_
