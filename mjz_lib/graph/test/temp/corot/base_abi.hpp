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

#include "../allocs/alloc_ref.hpp"
#ifndef MJZ_COROT_BASEABI_LIB_HPP_FILE_
#define MJZ_COROT_BASEABI_LIB_HPP_FILE_
MJZ_EXPORT namespace mjz {
  namespace corot_ns {
  template <version_t version_v> struct context_base_t {
    allocs_ns::alloc_base_ref_t<version_v> alloc{};
    constexpr static const bool is_threaded = false;
    static_assert(!is_threaded, "architechture is designed for single thread");
    MJZ_NCX_FN char *operator_new(std::size_t count,
                                  std::align_val_t al) const noexcept {
      std::size_t n = count + sizeof(void *);
      char *ptr =
          alloc
              .allocate_bytes(n, alloc.alloc_sigular_preapare_info_v(
                                     n, uintlen_t(al), is_threaded, true))
              .ptr;
      if (!ptr)
        return nullptr;
      cpy_aligned_bitcast(ptr + count, this);
      return ptr;
    }
    MJZ_NCX_FN void operator_delete(char *ptr, std::size_t count,
                                    std::align_val_t al) const noexcept {
      std::size_t n = count + sizeof(void *);
      alloc.deallocate_bytes({ptr, uintlen_t(n)},
                             alloc.alloc_sigular_preapare_info_v(
                                 n, uintlen_t(al), is_threaded, true));
    }
    MJZ_NCX_FN static void operator_delete(void *ptr_, std::size_t count,
                                           std::align_val_t al) noexcept {
      if (!ptr_)
        return;
      char *ptr = reinterpret_cast<char *>(ptr_);
      return cpy_aligned_bitcast<const context_base_t *>(ptr + count)
          ->operator_delete(ptr, count, al);
    }
  };

  template <version_t version_v> struct promise_base_t {
    context_base_t<version_v> *ctx{};
    std::coroutine_handle<> caller_handle{std::noop_coroutine()};
  };

  template <version_t version_v> struct suspend_if_t {
    bool sus{};
    MJZ_CX_FN suspend_if_t(bool sus_) : sus{sus_} {}
    MJZ_CX_FN bool await_ready() const noexcept { return sus; }
    MJZ_CX_FN void await_suspend(std::coroutine_handle<>) const noexcept {}
    MJZ_CX_FN void await_resume() const noexcept {}
  };
  template <version_t version_v> struct suspend_never_t {
    MJZ_CX_FN bool await_ready() const noexcept { return true; }
    MJZ_CX_FN void await_suspend(std::coroutine_handle<>) const noexcept {}
    MJZ_CX_FN void await_resume() const noexcept {}
  };
  template <version_t version_v> struct suspend_always_t {
    MJZ_CX_FN bool await_ready() const noexcept { return false; }
    MJZ_CX_FN void await_suspend(std::coroutine_handle<>) const noexcept {}
    MJZ_CX_FN void await_resume() const noexcept {}
  };
  template <class T, version_t version_v>
  concept awaitable_c = requires(T obj) {
    { obj.await_ready() };
    { obj.await_suspend() };
    { obj.await_resume() };
  } && []() noexcept {
    if (requires(T obj) {
          { obj.await_ready() } noexcept;
          { obj.await_suspend(nullptr) } noexcept;
          { obj.await_resume() } noexcept;
        })
      return true;

    return reinterpret_cast<const bool &>(*":( noexcept plz");
  }();

  template <version_t version_v> struct await_transfer_t {
    std::coroutine_handle<> h{std::noop_coroutine()};
    MJZ_CX_FN bool await_ready() const noexcept { return false; }
    MJZ_NCX_FN
    std::coroutine_handle<>
    await_suspend(std::coroutine_handle<>) const noexcept {
      return h;
    }
    MJZ_CX_FN void await_resume() const noexcept {}
  };
  template <class T> struct get_ref_await_tag_t {
    T *ref{};
    MJZ_CX_FN bool await_ready() const noexcept { return true; }
    MJZ_CX_FN void await_suspend(std::coroutine_handle<>) const noexcept {}
    MJZ_CX_FN optional_ref_t<T> await_resume() const noexcept { return ref; }
  };
  struct get_promise_tag_t {};
  struct get_return_tag_t {};

  template <version_t version_v, class future_type_t, class ret_t>
  struct promise_type_t : promise_base_t<version_v> {
    using context_base = context_base_t<version_v>;
    using suspend_never = suspend_never_t<version_v>;
    using suspend_always = suspend_always_t<version_v>;
    std::optional<ret_t> return_obj{};
    MJZ_DEFAULTED_CLASS(promise_type_t);
    template <typename... Ts>
    MJZ_NCX_FN promise_type_t(context_base &sch, Ts &&...) noexcept
        : promise_base_t<version_v>{&sch} {}
    template <typename... Ts>
    MJZ_NCX_FN promise_type_t(auto &&, context_base &sch, Ts &&...) noexcept
        : promise_base_t<version_v>{&sch} {}
    MJZ_NCX_FN future_type_t get_return_object() noexcept {
      return std::coroutine_handle<promise_type_t>::from_promise(*this);
    }
    static future_type_t get_return_object_on_allocation_failure() noexcept {
      return std::coroutine_handle<promise_type_t>{};
    }
    MJZ_NCX_FN suspend_never initial_suspend() noexcept { return {}; }
    MJZ_NCX_FN await_transfer_t<version_v> final_suspend() noexcept {
      return {this->caller_handle};
    }
    /* template <int = 0>
      requires std::same_as<void, ret_t>
    MJZ_NCX_FN void return_void() noexcept
    {}*/
    template <class... Ts> MJZ_NCX_FN void return_value(Ts &&...args) noexcept {
      static_assert(noexcept(return_obj.emplace(std::forward<Ts>(args)...)));
      return_obj.emplace(std::forward<Ts>(args)...);
    }
    MJZ_NCX_FN void return_value(std::nullopt_t) noexcept {
      return_obj.reset();
    }
    MJZ_NCX_FN void return_value(void_struct_t) noexcept {}
    MJZ_NCX_FN void unhandled_exception() noexcept {
      asserts(asserts.assume_rn, false);
    }
    template <awaitable_c<version_v> T>
    MJZ_NCX_FN decltype(auto) await_transform(T &&arg) noexcept {
      return std::forward<T>(arg);
    }
    MJZ_NCX_FN auto await_transform(get_promise_tag_t) noexcept {
      return get_ref_await_tag_t{this};
    }
    MJZ_NCX_FN auto await_transform(get_return_tag_t) noexcept {
      return get_ref_await_tag_t{&this->return_obj};
    }
    template <class... Ts>
    MJZ_NCX_FN await_transfer_t<version_v> yield_value(Ts &&...args) noexcept {
      static_assert(noexcept(return_obj.emplace(std::forward<Ts>(args)...)));
      return_obj.emplace(std::forward<Ts>(args)...);
      return {this->caller_handle};
    }
    template <typename... Ts>
    MJZ_NCX_FN static void *operator new(std::size_t count, std::align_val_t al,
                                         context_base &sch, Ts &&...) noexcept {
      return sch.operator_new(count, al);
    }
    template <typename... Ts>
    MJZ_NCX_FN static void *operator new(std::size_t count, context_base &sch,
                                         Ts &&...) noexcept {
      return sch.operator_new(count, std::align_val_t(default_new_align_z));
    }
    template <typename... Ts>
    MJZ_NCX_FN static void *operator new(std::size_t count, std::align_val_t al,
                                         auto &&, context_base &sch,
                                         Ts &&...) noexcept {
      return sch.operator_new(count, al);
    }
    template <typename... Ts>
    MJZ_NCX_FN static void *operator new(std::size_t count, auto &&,
                                         context_base &sch, Ts &&...) noexcept {
      return sch.operator_new(count, std::align_val_t(default_new_align_z));
    }
    MJZ_NCX_FN static void operator delete(void *ptr, std::size_t sz,
                                           std::align_val_t al) noexcept {
      return context_base::operator_delete(ptr, sz, al);
    }
    MJZ_NCX_FN static void operator delete(void *ptr, std::size_t sz) noexcept {
      return context_base::operator_delete(
          ptr, sz, std::align_val_t(default_new_align_z));
    }
    template <typename... Ts>
    MJZ_DEPRECATED_R("context_base& must be the first pram")
    static void *operator new(std::size_t n, Ts &&...) noexcept = delete;
    template <typename... Ts>
    MJZ_DEPRECATED_R("context_base& must be the first pram")
    static void operator delete(void *p, Ts &&...) noexcept = delete;
  };
  template <version_t version_v, class ret_t> struct future_t {
    MJZ_NO_CPY(future_t);
    using promise_type =
        promise_type_t<version_v, future_t<version_v, ret_t>, ret_t>;
    std::coroutine_handle<promise_type> h{};
    MJZ_CX_FN future_t(std::coroutine_handle<promise_type> h_) noexcept
        : h{h_} {}
    MJZ_CX_FN ~future_t() noexcept {
      if (!h)
        return;
      h.destroy();
    }
    MJZ_CX_FN future_t(future_t &&other) noexcept
        : h{std::exchange(other.h, {})} {}
    MJZ_CX_FN future_t &operator=(future_t &&other) noexcept {
      std::destroy_at(this);
      std::construct_at(this, std::move(other));
    }

    MJZ_CX_FN bool await_ready() const noexcept { return !h || h.done(); }
    MJZ_NCX_FN
    std::coroutine_handle<>
    await_suspend(std::coroutine_handle<> caller_handle) const noexcept {
      if (!h)
        return std::noop_coroutine();
      h.promise().caller_handle = caller_handle;
      return h;
    }
    MJZ_CX_FN optional_ref_t<ret_t> await_resume() const noexcept {
      if (!h)
        return nullptr;
      h.promise().caller_handle = std::noop_coroutine();
      if (!h.promise().return_obj)
        return nullptr;
      return &*h.promise().return_obj;
    }
  };
  }; // namespace corot_ns
}; // namespace mjz

#endif // MJZ_COROT_BASEABI_LIB_HPP_FILE_