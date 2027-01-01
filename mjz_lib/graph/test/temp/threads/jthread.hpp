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

#ifndef MJZ_THREADS_jthread_LIB_HPP_FILE_
#define MJZ_THREADS_jthread_LIB_HPP_FILE_
MJZ_EXPORT namespace mjz::threads_ns {
  MJZ_CX_ND_FN uintlen_t hardware_concurrency() noexcept {
    MJZ_IF_CONSTEVAL { return 1; }
    return std::jthread::hardware_concurrency();
  }
  template <partial_same_as<totally_empty_type_t> = totally_empty_type_t>
  class jthread : protected runtime_only_union_mimic_t<std::jthread> {

  private:
    template <class lambda_t, class... args_t>
    MJZ_CE_FN static void check_args() noexcept
      requires(mjz_jthread_can_create_c_<lambda_t, args_t...>)
    {
      asserts(mjz_jthread_can_create_c_<lambda_t, args_t...>,
              "the arguments are not decayable");
    }

  public:
    using id = better_runtime_only_union_mimic_t<std::jthread::id>;
    using native_handle_type =
        better_runtime_only_union_mimic_t<std::jthread::native_handle_type>;
    using stop_token = better_runtime_only_union_mimic_t<std::stop_token>;
    using stop_source = better_runtime_only_union_mimic_t<std::stop_source>;

    MJZ_CX_FN jthread() noexcept : runtime_only_union_mimic_t() {}
    template <class lambda_t, class... args_t>

    MJZ_CX_ND_FN explicit jthread(lambda_t &&lambda, args_t &&...args) noexcept
        : runtime_only_union_mimic_t() {
      auto cx_caller_function = [&]() noexcept {
        [](std::decay_t<lambda_t> mimic_lambda,
           std::decay_t<args_t>... mimic_args) noexcept {
          (void)std::forward<std::decay_t<lambda_t>>(mimic_lambda)(
              std::forward<std::decay_t<args_t>>(mimic_args)...);
        }(std::forward<lambda_t>(lambda), std::forward<args_t>(args)...);
      };
      check_args<lambda_t, args_t...>();
      MJZ_IF_CONSTEVAL {
        cx_caller_function();
        return;
      }
      if (!(MJZ_NOEXCEPT {
            std::construct_at(get_ptr(), std::forward<lambda_t>(lambda),
                              std::forward<args_t>(args)...);
          })) {
        cx_caller_function();
        std::construct_at(get_ptr());
      }
    }

    MJZ_CX_FN ~jthread() noexcept {
      MJZ_IF_CONSTEVAL { return; }
      std::destroy_at(get_ptr());
    }
    MJZ_CX_ND_FN jthread(jthread &&) noexcept = default;
    MJZ_NO_CPY(jthread);
    MJZ_CX_FN jthread &operator=(jthread &&Other) noexcept {
      if (this == &Other)
        return *this;
      MJZ_IF_CONSTEVAL { return *this; }
      get_ref() = std::move(Other.get_ref());
      return *this;
    }

    MJZ_CX_FN void swap(jthread &Other) noexcept {
      MJZ_IF_CONSTEVAL { return; }
      get_ref().swap(Other.get_ref());
      return;
    }

    MJZ_CX_ND_FN bool joinable() const noexcept {
      MJZ_IF_CONSTEVAL { return true; }
      return get_ref().joinable();
    }

    MJZ_CX_ND_FN success_t join() noexcept {
      MJZ_IF_CONSTEVAL { return true; }
      return MJZ_NOEXCEPT { get_ref().join(); };
    }

    MJZ_CX_ND_FN success_t detach() noexcept {
      MJZ_IF_CONSTEVAL { return true; }
      return MJZ_NOEXCEPT { get_ref().detach(); };
    }

    MJZ_CX_ND_FN id get_id() const noexcept {
      MJZ_IF_CONSTEVAL { return {}; }
      id idv{};
      idv.get_ref() = get_ref().get_id();
      return idv;
    }

    MJZ_CX_ND_FN native_handle_type
    native_handle(std::same_as<std::nullopt_t> auto = nullopt) noexcept
      requires(requires(std::jthread obj) {
        { obj.native_handle() } noexcept;
      })
    {
      MJZ_IF_CONSTEVAL { return {}; }
      return get_ref().native_handle();
    }

    MJZ_CX_ND_FN stop_source get_stop_source() noexcept {
      MJZ_IF_CONSTEVAL { return {}; }
      return get_ref().get_stop_source();
    }

    MJZ_CX_ND_FN stop_token get_stop_token() const noexcept {
      MJZ_IF_CONSTEVAL { return {}; }
      return get_ref().get_stop_token();
    }

    MJZ_CX_FN success_t request_stop() noexcept {
      MJZ_IF_CONSTEVAL { return {}; }
      return get_ref().request_stop();
    }

    MJZ_CX_FN friend void swap(jthread &lhs, jthread &rhs) noexcept {
      lhs.swap(rhs);
    }

    MJZ_CX_ND_FN static uintlen_t hardware_concurrency() noexcept {
      return mjz::threads_ns::hardware_concurrency();
    }
  };

} // namespace mjz::threads_ns
#endif // MJZ_THREADS_jthread_LIB_HPP_FILE_