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
//
#ifndef MJZ_BYTE_FORMATTING_opt_formatters_HPP_FILE_
#define MJZ_BYTE_FORMATTING_opt_formatters_HPP_FILE_

MJZ_EXPORT namespace mjz::bstr_ns::format_ns {
  template <version_t version_v, typename T> struct is_opt_arg_t {};

  template <version_t version_v, typename T>
  struct is_opt_arg_t<version_v, optional_ref_t<T>> {
    using type = T &;
  };

  template <version_t version_v, typename T>
  struct is_opt_arg_t<version_v, std::optional<T>> {
    using type = T;
  };
  MJZ_DISABLE_ALL_WANINGS_START_;
  template <version_t version_v, typename T> struct decay_optimize_opt_to_t {
    std::optional<T> obj;
    template <typename U>
    MJZ_CX_FN decay_optimize_opt_to_t(const std::optional<U> &arg) noexcept
        : obj(arg ? std::optional<T>(
                        to_final_type_fn<version_v,
                                         const std::remove_const_t<U> &>(*arg))
                  : std::optional<T>{}) {}
    template <typename U>
    MJZ_CX_FN decay_optimize_opt_to_t(const optional_ref_t<U> &arg) noexcept
        : obj(arg ? std::optional<T>(
                        to_final_type_fn<version_v,
                                         const std::remove_const_t<U> &>(*arg))
                  : std::optional<T>{}) {}
    MJZ_CX_FN explicit operator bool() const noexcept { return bool(obj); }
    MJZ_CX_FN decltype(auto) operator*() const noexcept { return *obj; }
  };
  MJZ_DISABLE_ALL_WANINGS_END_;

  template <version_t version_v, typename T>
  struct is_opt_arg_t<version_v, decay_optimize_opt_to_t<version_v, T>> {
    using type = T;
  };
  template <version_t version_v, typename T_>
    requires(!!std::is_reference_v<T_>)
  struct decay_optimize_opt_to_t<version_v, T_> {
    using T = std::remove_reference_t<T_>;
    optional_ref_t<T> obj;
    MJZ_CX_FN decay_optimize_opt_to_t(auto &&arg) noexcept
        : obj(arg ? optional_ref_t<T>(*std::addressof(
                        to_final_type_fn<version_v, decltype(*arg)>(*arg)))
                  : optional_ref_t<T>{}) {}
    MJZ_CX_FN explicit operator bool() const noexcept { return bool(obj); }
    MJZ_CX_FN decltype(auto) operator*() const noexcept { return *obj; }
  };
  MJZ_DISABLE_ALL_WANINGS_START_;
  template <version_t version_v, class T_>
    requires requires() {
      typename is_opt_arg_t<version_v, std::remove_cvref_t<T_>>::type;
    }
  struct default_formatter_t<version_v, T_, 20> {
    using T1 = typename is_opt_arg_t<version_v, std::remove_cvref_t<T_>>::type;
    using T = const std::remove_const_t<T1>;
    MJZ_MCONSTANT(bool) no_perfect_forwarding_v = true;
    MJZ_MCONSTANT(bool) can_bitcast_optimize_v = true;
    MJZ_MCONSTANT(bool) can_have_cx_formatter_v = true;
    using CVT_pv = const std::remove_reference_t<T> &;
    using Formatter =
        typename format_context_t<version_v>::template formatter_type<CVT_pv>;
    Formatter formatter{};
    using decay_optimize_to_t =
        decay_optimize_opt_to_t<version_v,
                                decltype(to_final_type_fn<version_v, T>(
                                    get_invalid_T_obj<T>()))>;
    MJZ_CX_FN success_t parse(parse_context_t<version_v> &ctx) noexcept {
      return formatter.parse(ctx);
    };
    MJZ_CX_FN success_t
    format(auto &&arg, format_context_t<version_v> &ctx) const noexcept {
      if (!arg)
        return true;
      return formatter.format(*arg, ctx);
    };

    MJZ_CX_FN static success_t arg_name(auto &&arg,
                                        hash_context_t<version_v> &ctx) noexcept
      requires(noexcept(Formatter::arg_name(* arg, ctx)))
    {
      if (!arg)
        return true;
      return Formatter::arg_name(*arg, ctx);
    }
  };
  MJZ_DISABLE_ALL_WANINGS_END_;
} // namespace mjz::bstr_ns::format_ns

#endif // MJZ_BYTE_FORMATTING_opt_formatters_HPP_FILE_

/**/