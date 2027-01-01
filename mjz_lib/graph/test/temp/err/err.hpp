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

#include "../byte_str/views.hpp"

#ifndef MJZ_ERR_FILE_HPP_
#define MJZ_ERR_FILE_HPP_
MJZ_EXPORT namespace mjz::any_ns {
  template <version_t version_v> struct basic_any_t;
};
MJZ_EXPORT namespace mjz::err_ns {
  template <version_t version_v> struct error_category_t;

  template <version_t version_v>
  struct MJZ_trivially_relocatable error_code_data_t {
    union val_t {
      char raw[sizeof(uintptr_t)];
      uintptr_t val;
      const void_struct_t *ref;
    };
    using eptr_t = optional_ref_t<const error_category_t<version_v>>;
    val_t val{};
    eptr_t ptr{};
  };

  template <version_t version_v> struct error_category_t : void_struct_t {
    using data_t = error_code_data_t<version_v>;
    data_t (*copy_fnp)(data_t) noexcept {};
    void (*destroy_fnp)(data_t) noexcept {};
    bstr_ns::base_lazy_view_t<version_v> (*msg_fnp)(const data_t &,
                                                    const void_struct_t *pram,
                                                    bool traced) noexcept {};
    std::partial_ordering (*compare_fnp)(data_t rhs, data_t lhs) noexcept {};
    bstr_ns::basic_string_view_t<version_v> (*name_fnp)(
        const data_t &, const void_struct_t *pram) noexcept {};
    data_t (*default_fnp)(data_t, const void_struct_t *pram) noexcept {};
    uintlen_t (*hash_fnp)(data_t) noexcept {};
    success_t (*to_any_fnp)(mjz::any_ns::basic_any_t<version_v> &out, data_t,
                            const void_struct_t *pram) noexcept {};
  };

  template <version_t version_v, typename T> struct make_error_code_t {
    MJZ_CX_FN static error_code_data_t<version_v>
    make(auto &&...) noexcept = delete;
    MJZ_CX_FN static std::optional<T>
        move_cast_to(error_code_data_t<version_v>) noexcept = delete;
    MJZ_CX_FN static bool
        is_castable(error_code_data_t<version_v>) noexcept = delete;
  };

  template <typename T, version_t version_v>
  concept make_error_code_c = requires(T obj,
                                       error_code_data_t<version_v> data) {
    {
      make_error_code_t<version_v, std::remove_cvref_t<T>>::make(obj)
    } noexcept -> std::same_as<error_code_data_t<version_v>>;
    {
      make_error_code_t<version_v, std::remove_cvref_t<T>>::is_castable(data)
    } noexcept -> std::same_as<bool>;
    {
      make_error_code_t<version_v, std::remove_cvref_t<T>>::move_cast_to(data)
    } noexcept -> std::same_as<std::optional<T>>;
  };

  template <version_t version_v>
  class MJZ_trivially_relocatable error_code_t : void_struct_t {
    using eptr_t = typename error_code_data_t<version_v>::eptr_t;
    using val_t = typename error_code_data_t<version_v>::val_t;
    constexpr static inline auto no_message_ret =
        bstr_ns::basic_string_view_t<version_v>{"[Error] no msg"}
            .to_base_lazy_pv_fn_(unsafe_ns::unsafe_v);
    error_code_data_t<version_v> m{};

  public:
    MJZ_CX_FN error_code_t(error_code_t &&other) noexcept
        : error_code_t{std::exchange(other.m, {})} {}
    MJZ_CX_FN error_code_t(eptr_t p = nullptr) noexcept
        : error_code_t{val_t{}, p} {};
    template <make_error_code_c<version_v> T>
    MJZ_CX_FN error_code_t(T e) noexcept
        : error_code_t(
              make_error_code_t<version_v, std::remove_cvref_t<T>>::make(e)) {}

    MJZ_CX_FN error_code_t(val_t val_, eptr_t cat) noexcept
        : m{.val{val_}, .ptr{cat}} {}
    MJZ_CX_FN error_code_t(error_code_data_t<version_v> e) noexcept
        : error_code_t{e.val, e.ptr} {}
    MJZ_CX_FN error_code_t(const error_code_t &other) noexcept
        : m{other.m.ptr && other.m.ptr->copy_fnp
                ? other.m.ptr->copy_fnp(other.m)
                : other.m} {}
    MJZ_CX_FN error_code_t &operator=(const error_code_t &other) noexcept {

      if (this == &other)
        return *this;
      *this = error_code_t(other);
    }
    MJZ_CX_FN error_code_t &operator=(error_code_t &&other) noexcept {
      if (this == &other)
        return *this;
      MJZ_UNUSED error_code_t temp{
          std::exchange(m, std::exchange(other.m, {}))};
      return *this;
    }

    MJZ_CX_FN void clear() noexcept {
      auto r = std::exchange(m, {});
      if (r.ptr && r.ptr->destroy_fnp)
        return r.ptr->destroy_fnp(r);
      return;
    }
    MJZ_CX_FN ~error_code_t() noexcept { clear(); }

    // observers
    MJZ_CX_FN val_t value() const noexcept { return m.val; }
    MJZ_CX_FN eptr_t category() const noexcept { return m.ptr; }
    MJZ_CX_FN error_code_t default_error_condition(
        const void_struct_t *pram = nullptr) const noexcept {
      return m.ptr ? error_code_t{m.ptr->default_fnp(m, pram)}
                   : error_code_t{*this};
    }
    MJZ_CX_FN bstr_ns::basic_string_view_t<version_v>
    name(const void_struct_t *pram = nullptr) const noexcept {
      if (!m.ptr)
        return {};
      if (!m.ptr->name_fnp)
        return "[Error]";
      return m.ptr->name_fnp(m, pram);
    }
    MJZ_CX_FN bstr_ns::base_lazy_view_t<version_v>
    message(bool traced = true,
            const void_struct_t *pram = nullptr) const noexcept {
      if (!m.ptr)
        return {};
      if (!m.ptr->msg_fnp)
        return no_message_ret;
      return m.ptr->msg_fnp(m, pram, traced);
    }
    MJZ_CX_FN explicit operator bool() const noexcept { return !!m.ptr; }

    MJZ_CX_FN bool operator==(const error_code_t &rhs) const noexcept {
      return (*this <=> rhs) == std::partial_ordering::equivalent;
    }
    MJZ_CX_FN bool is_same_type(const error_code_t &rhs) const noexcept {
      return m.ptr == rhs.m.ptr;
    }

    template <make_error_code_c<version_v> T>
    MJZ_CX_FN bool is_same_type() const noexcept {
      return make_error_code_t<version_v, std::remove_cvref_t<T>>::is_castable(
          m);
    }
    template <class T> MJZ_CX_FN bool can_cast() const noexcept {
      if constexpr (make_error_code_c<T, version_v>) {
        return is_same_type<T>();
      }
      return false;
    }
    template <make_error_code_c<version_v> T>
    MJZ_CX_FN std::optional<T> cast_to() && noexcept {
      return make_error_code_t<version_v, std::remove_cvref_t<T>>::move_cast_to(
          std::exchange(m, {}));
    }
    template <make_error_code_c<version_v> T>
    MJZ_CX_FN std::optional<T> cast_to() const & noexcept {
      return error_code_t(*this).cast_to<T>();
    }
    MJZ_CX_FN std::partial_ordering
    operator<=>(const error_code_t &rhs) const noexcept {
      if (m.ptr && m.ptr->compare_fnp)
        return m.ptr->compare_fnp(m, rhs.m);
      return std::partial_ordering::unordered;
    }
    MJZ_CX_FN uintlen_t hash() const noexcept {
      if (!m.ptr || !m.ptr->hash_fnp)
        return {};
      return m.ptr->hash_fnp(m);
    }
    MJZ_CX_FN success_t
    to_any(mjz::any_ns::basic_any_t<version_v> &out,
           const void_struct_t *pram = nullptr) && noexcept {
      if (!m.ptr || !m.ptr->to_any_fnp)
        return false;
      return m.ptr->to_any_fnp(out, std::exchange(m, {}), pram);
    }
    MJZ_CX_FN success_t
    make_any(mjz::any_ns::basic_any_t<version_v> &out,
             const void_struct_t *pram = nullptr) const & noexcept {
      return error_code_t(*this).to_any(out, pram);
    }
    using lazy_view_t = bstr_ns::base_lazy_view_t<version_v>;
    MJZ_CX_FN lazy_view_t
    to_base_lazy_pv_fn_(unsafe_ns::i_know_what_im_doing_t) const noexcept {
      return message();
    }

    MJZ_CX_FN error_code_data_t<version_v> release() && noexcept {
      return std::exchange(m, {});
    }
  };
}; // namespace mjz::err_ns
#endif // MJZ_ERR_FILE_HPP_