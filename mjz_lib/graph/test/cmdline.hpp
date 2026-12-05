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
#ifndef MJZ_SRC_cmdline_base_FILE_
#define MJZ_SRC_cmdline_base_FILE_
#include "../../tuple.hpp"
#include "../../uintN.hpp"
#include "../../versions.hpp"
#include <concepts>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

// ------------------------------------------------------------------
// the constexpr command-line parser .
//
// pieces :
//   split_args ( string ) -> cx_args_t      : the tokenizer ( constexpr ,
//       zero-copy views into the source string , no allocation ) .
//   main_args_t                            : the type-safe replacement of
//       ( argc , argv ) that the mains take ( see MJZ_MAIN ) ; built from
//       real argv OR from a constexpr string of args .
//   val_opt_t<T> / flag_opt_t + tuple_t    : the typed option spec .
//   parse ( spec , args ) -> parse_result_t: the typed parse ( constexpr ) .
//       the result carries a tuple_t of TYPED values ( structured
//       bindings and get<I> work ) , plus the first error , if any .
//
// the string grammar ( split_args ) :
//   - runs of whitespace separate tokens ; views point into the source .
//   - ' x ' and " x " quote a whole token ( the quotes are not part of
//     it ) . no escapes are processed inside quotes and a quote only
//     opens at a token start -- mid-token quotes are ordinary chars .
//     an unterminated quote is errc_t::bad_token .
//   - '#' at a token start comments out the rest of the line .
//   - the first token of from_string ( ) is the program name ( argv0 ) .
//
// the option grammar ( parse ) :
//   - '--' alone ends the options , the rest are positionals .
//   - '--name value' and '--name=value' are the same thing .
//   - a bare token ( no '-' ) also ends the options ( positionals ) .
//   - single-dash '-x' is an error : only long options are supported .
//   - repeated options : the last one wins .
//   - unknown '--x' : errc_t::unknown_option ( strict , type-safe ) .
//
// the typed values ( val_opt_t<T> ) :
//   - T integral : ' 123 ' , ' 0x1f ' , ' 0b101 ' , ' 0o755 ' , ' + 7 '
//     ( a plain leading ' 0 ' is decimal , NOT octal ) ; overflow and a
//     '-' on an unsigned type are errors ( no strtoull surprises ) .
//   - T bool : ' 1/0 ' , ' true/false ' , ' yes/no ' , ' on/off '
//     ( case-insensitive ) .
//   - T string_view : the token verbatim .
//
// the whole pipeline is constexpr : a command line written as a
// constexpr string is tokenized , parsed and its typed values proven
// with static_assert ( see tests/graph_tests.cpp ) .
// ------------------------------------------------------------------

MJZ_EXPORT namespace mjz {
  namespace cmdline_ns {

  // the inline token capacity of the default argument holders (
  // allocation optimization : no heap anywhere in this header ) .
  inline constexpr uintlen_t default_args_capacity_v = 64;

  enum class errc_t : uintlen_t {
    ok = 0,
    // a '--x' token matched nothing in the spec
    unknown_option,
    // a valued option met the end of the tokens
    missing_value,
    // the value token did not convert into the option 's type
    bad_value,
    // the token stream itself is malformed ( unterminated quote )
    bad_token,
    // more tokens than the inline capacity
    too_many_args,
  };

  MJZ_CX_ND_FN std::string_view errc_message(errc_t errc_) noexcept {
    switch (errc_) {
    case errc_t::ok:
      return "ok";
    case errc_t::unknown_option:
      return "unknown option";
    case errc_t::missing_value:
      return "missing value";
    case errc_t::bad_value:
      return "bad value";
    case errc_t::bad_token:
      return "bad token";
    default:
      return "too many args";
    }
  }

  // ------------------------------------------------------------------
  // the token array : the tokens are views into whatever storage the
  // caller parsed from ( the argv strings , or a string literal with
  // static storage ) , so the holder is copyable and never dangles as
  // long as that source lives .
  // ------------------------------------------------------------------
  template <uintlen_t capacity_v = default_args_capacity_v> struct cx_args_t {
    static_assert(capacity_v, "the token capacity must not be zero");

    std::string_view tokens_[capacity_v]{};
    uintlen_t count_{};
    errc_t errc_{errc_t::ok};

    MJZ_CX_FN uintlen_t size() const noexcept { return count_; }
    MJZ_CX_FN bool empty() const noexcept { return !count_; }
    MJZ_CX_FN errc_t errc() const noexcept { return errc_; }
    MJZ_CX_FN bool ok() const noexcept { return errc_ == errc_t::ok; }
    MJZ_CX_FN explicit operator bool() const noexcept { return ok(); }
    MJZ_CX_FN std::string_view operator[](uintlen_t i_) const noexcept {
      asserts(i_ < count_);
      return tokens_[i_];
    }
    // span / range views over the live tokens ( c++20 ranges friendly ) :
    MJZ_CX_ND_FN const std::string_view *begin() const noexcept {
      return tokens_;
    }
    MJZ_CX_ND_FN const std::string_view *end() const noexcept {
      return tokens_ + count_;
    }
    MJZ_CX_FN std::span<const std::string_view> span() const noexcept {
      return std::span<const std::string_view>{tokens_, count_};
    }
    // the positional tail from a token index ( parse ( ) .rest_begin_ ) :
    MJZ_CX_FN std::span<const std::string_view>
    tail(uintlen_t from_) const noexcept {
      if (from_ < count_)
        return std::span<const std::string_view>{tokens_ + from_,
                                                 count_ - from_};
      return {};
    }
  };

  MJZ_CX_FN bool is_cmdline_space_(char c_) noexcept {
    return ' ' == c_ || '\t' == c_ || '\n' == c_ || '\r' == c_ || '\v' == c_ ||
           '\f' == c_;
  }

  // ------------------------------------------------------------------
  // the constexpr tokenizer . see the header comment for the grammar .
  // ------------------------------------------------------------------
  template <uintlen_t capacity_v = default_args_capacity_v>
  MJZ_CX_ND_FN cx_args_t<capacity_v>
  split_args(std::string_view cmdline_) noexcept {
    cx_args_t<capacity_v> ret{};
    const char *const s_ = cmdline_.data();
    const uintlen_t n_ = uintlen_t(cmdline_.size());
    uintlen_t i_{};
    while (i_ < n_) {
      while (i_ < n_ && is_cmdline_space_(s_[i_]))
        ++i_;
      if (i_ >= n_)
        break;
      if ('#' == s_[i_]) {
        // a comment : to the end of the line
        while (i_ < n_ && '\n' != s_[i_])
          ++i_;
        continue;
      }
      uintlen_t begin_ = i_;
      uintlen_t end_ = i_;
      if ('\'' == s_[i_] || '"' == s_[i_]) {
        // a quoted token : the quotes themselves are not part of it
        const char quote_ = s_[i_];
        begin_ = ++i_;
        while (i_ < n_ && quote_ != s_[i_])
          ++i_;
        if (i_ >= n_) {
          ret.errc_ = errc_t::bad_token;
          ret.count_ = {};
          return ret;
        }
        end_ = i_;
        ++i_;
      } else {
        while (i_ < n_ && !is_cmdline_space_(s_[i_]))
          ++i_;
        end_ = i_;
      }
      if (ret.count_ < capacity_v) {
        ret.tokens_[ret.count_++] =
            std::string_view{s_ + begin_, end_ - begin_};
      } else {
        ret.errc_ = errc_t::too_many_args;
        return ret;
      }
    }
    return ret;
  }

  // ------------------------------------------------------------------
  // the typed conversions . every failure is reported ( type safety :
  // no wrapping , no silent '-' on unsigned , no errno ) .
  // ------------------------------------------------------------------
  MJZ_CX_ND_FN uint8_t cmdline_digit_value_(char c_) noexcept {
    if ('0' <= c_ && c_ <= '9')
      return uint8_t(c_ - '0');
    if ('a' <= c_ && c_ <= 'f')
      return uint8_t(c_ - 'a' + 10);
    if ('A' <= c_ && c_ <= 'F')
      return uint8_t(c_ - 'A' + 10);
    return uint8_t(0xff);
  }

  template <typename T_>
  requires(std::integral<T_> && !std::same_as<T_, bool>) MJZ_CX_ND_FN
      bool try_from_ascii(std::string_view text_, T_ &out_) noexcept {
    out_ = T_{};
    const uintlen_t n_ = uintlen_t(text_.size());
    if (!n_)
      return false;
    uintlen_t i_{};
    bool negative_{};
    if ('+' == text_[0] || '-' == text_[0]) {
      if constexpr (std::unsigned_integral<T_>) {
        // a '-' on an unsigned type is an error , not a wrap-around
        if ('-' == text_[0])
          return false;
      } else {
        negative_ = ('-' == text_[0]);
      }
      i_ = 1;
      if (i_ >= n_)
        return false;
    }
    uint8_t base_{10};
    if (n_ - i_ > 2 && '0' == text_[i_]) {
      const char p_ = char(text_[i_ + 1] | 0x20);
      if ('x' == p_) {
        base_ = 16;
        i_ += 2;
      } else if ('b' == p_) {
        base_ = 2;
        i_ += 2;
      } else if ('o' == p_) {
        base_ = 8;
        i_ += 2;
      }
      if (i_ >= n_)
        return false;
    }
    // the accumulator is at least as wide as T_ : the 128-bit arm is
    // the lib 's own fixed width unsigned integer -- the native __int128
    // of gcc / clang never appears ( msvc has no such keyword , and the
    // msvc-runtime link has no __udivti3 for its division ) . the word
    // split carries the wider builtins in and out of the lib type , so
    // the keyword is never named in a parsed type-id either .
    using acc_t_ = std::conditional_t<(sizeof(T_) <= sizeof(uint64_t)),
                                      uint64_t, uintN_t<version_t{}, 128>>;
    // the runtime value back into T_ ( captureless -- it only names T_ ) .
    const auto value_of_ = [](const acc_t_ &acc_) noexcept {
      if constexpr (sizeof(T_) <= sizeof(uint64_t)) {
        return T_(acc_);
      } else {
        return T_(T_(acc_.nth_word(0)) + (T_(acc_.nth_word(1)) << 64));
      }
    };
    acc_t_ acc_{};
    // the captureless bound lambdas carry the word split inline : only
    // the taken if-constexpr arm is instantiated , so msvc never parses
    // a shift of the native 128-bit builtins it does not have .
    constexpr acc_t_ pos_bound_ = [] {
      if constexpr (sizeof(T_) <= sizeof(uint64_t))
        return acc_t_(uint64_t(std::numeric_limits<T_>::max()));
      else
        return acc_t_(uint64_t(std::numeric_limits<T_>::max()),
                      uint64_t(std::numeric_limits<T_>::max() >> 64));
    }();
    constexpr acc_t_ neg_bound_ = [] {
      if constexpr (std::signed_integral<T_>)
        if constexpr (sizeof(T_) <= sizeof(uint64_t))
          return acc_t_(0) - acc_t_(uint64_t(std::numeric_limits<T_>::min()));
        else
          return acc_t_(0) -
                 acc_t_(uint64_t(std::numeric_limits<T_>::min()),
                        uint64_t(std::numeric_limits<T_>::min() >> 64));
      else
        return acc_t_(0);
    }();
    const acc_t_ bound_ = negative_ ? neg_bound_ : pos_bound_;
    for (; i_ < n_; ++i_) {
      const uint8_t d_ = cmdline_digit_value_(text_[i_]);
      if (d_ >= base_)
        return false;
      // acc_*base_ + d_ <= bound_ , checked without overflowing acc_
      if (acc_ > (bound_ - acc_t_(d_)) / acc_t_(base_))
        return false;
      acc_ = acc_ * acc_t_(base_) + acc_t_(d_);
    }
    if constexpr (std::signed_integral<T_>) {
      if (negative_) {
        if (acc_ == neg_bound_) {
          out_ = std::numeric_limits<T_>::min();
          return true;
        }
        out_ = T_(T_(0) - value_of_(acc_));
        return true;
      }
    }
    out_ = value_of_(acc_);
    return true;
  }

  template <typename T_>
  requires(std::same_as<T_, bool>) MJZ_CX_ND_FN
      bool try_from_ascii(std::string_view text_, T_ &out_) noexcept {
    out_ = false;
    if (text_.size() != 1 && text_.size() != 2 && text_.size() != 3 &&
        text_.size() != 4 && text_.size() != 5)
      return false;
    auto lower_ = [](char c_) { return char(c_ | 0x20); };
    switch (text_.size()) {
    case 1:
      if ('1' == text_[0]) {
        out_ = true;
        return true;
      }
      if ('0' == text_[0])
        return true;
      return false;
    case 2: // no / on
      if ('n' == lower_(text_[0]) && 'o' == lower_(text_[1])) {
        out_ = false;
        return true;
      }
      if ('o' == lower_(text_[0]) && 'n' == lower_(text_[1])) {
        out_ = true;
        return true;
      }
      return false;
    case 3: // yes / off
      if ('y' == lower_(text_[0]) && 'e' == lower_(text_[1]) &&
          's' == lower_(text_[2])) {
        out_ = true;
        return true;
      }
      if ('o' == lower_(text_[0]) && 'f' == lower_(text_[1]) &&
          'f' == lower_(text_[2]))
        return true;
      return false;
    case 4: // true
      if ('t' == lower_(text_[0]) && 'r' == lower_(text_[1]) &&
          'u' == lower_(text_[2]) && 'e' == lower_(text_[3])) {
        out_ = true;
        return true;
      }
      return false;
    default: // false
      if ('f' == lower_(text_[0]) && 'a' == lower_(text_[1]) &&
          'l' == lower_(text_[2]) && 's' == lower_(text_[3]) &&
          'e' == lower_(text_[4]))
        return true;
      return false;
    }
  }

  // ------------------------------------------------------------------
  // the option spec pieces .
  //   flag_opt_t : a valueless option , presence sets it ( default
  //                false ) .
  //   val_opt_t<T> : a typed option with a default value .
  // ------------------------------------------------------------------
  struct flag_opt_t {
    std::string_view name_{};
    bool default_{false};
  };

  template <typename T_> struct val_opt_t {
    using value_t = T_;
    std::string_view name_{};
    T_ default_{};
  };

  // the typed value an option contributes to the parse result :
  // a flag -> bool , a valued option -> its T_ . anything else is not a
  // spec ( the primary is left undefined on purpose ) .
  template <typename spec_t_> struct value_type_of_impl_t;
  template <typename T_>
  struct value_type_of_impl_t<val_opt_t<T_>> : std::type_identity<T_> {};
  template <>
  struct value_type_of_impl_t<flag_opt_t> : std::type_identity<bool> {};
  template <typename spec_t_>
  using value_type_of_t = typename value_type_of_impl_t<spec_t_>::type;

  // ------------------------------------------------------------------
  // the typed parse result : values_ ( a tuple_t in the spec order ) ,
  // the first error and where it happened .
  // rest_begin_ is the index of the first positional token ( or
  // uintlen_t(-1) when the whole command line was options ) .
  // ------------------------------------------------------------------
  template <typename... specs_t_> struct parse_result_t {
    tuple_t<value_type_of_t<specs_t_>...> values_{};
    errc_t errc_{errc_t::ok};
    uintlen_t bad_token_{};
    std::string_view bad_name_{};
    uintlen_t rest_begin_{uintlen_t(-1)};

    MJZ_CX_FN bool ok() const noexcept { return errc_ == errc_t::ok; }
    MJZ_CX_FN explicit operator bool() const noexcept { return ok(); }
    MJZ_CX_FN errc_t errc() const noexcept { return errc_; }
    template <uintlen_t I_> MJZ_CX_AL_FN decltype(auto) get() const noexcept {
      return values_.template get<I_>();
    }
    // true when a positional tail exists ( after '--' or a bare token )
    MJZ_CX_FN bool has_rest() const noexcept {
      return rest_begin_ != uintlen_t(-1);
    }
  };

  // ------------------------------------------------------------------
  // the parser . args_t_ is anything with size ( ) and operator [ ]
  // ( cx_args_t , main_args_t ) . the spec is a tuple_t of
  // flag_opt_t / val_opt_t , in the result 's value order .
  // ------------------------------------------------------------------
  template <typename... specs_t_, typename args_t_>
  MJZ_CX_ND_FN auto parse(const tuple_t<specs_t_...> &spec_,
                          const args_t_ &args_) noexcept {
    parse_result_t<specs_t_...> ret{};
    // every option starts at its default
    [&]<uintlen_t... Is_>(std::index_sequence<Is_...>) {
      ((ret.values_.template get<Is_>() = spec_.template get<Is_>().default_),
       ...);
    }
    (std::make_index_sequence<sizeof...(specs_t_)>{});

    const uintlen_t n_ = args_.size();
    for (uintlen_t i_{}; i_ < n_; ++i_) {
      const std::string_view tok_ = args_[i_];
      if ("--" == tok_) {
        ret.rest_begin_ = i_ + 1;
        break;
      }
      if (tok_.size() >= 2 && '-' == tok_[0] && '-' == tok_[1]) {
        std::string_view name_ = tok_;
        std::string_view inline_value_{};
        bool has_inline_{false};
        const auto eq_ = tok_.find('=');
        if (eq_ != std::string_view::npos) {
          name_ = tok_.substr(0, eq_);
          inline_value_ = tok_.substr(eq_ + 1);
          has_inline_ = true;
        }
        bool matched_{false};
        [&]<uintlen_t... Is_>(std::index_sequence<Is_...>) {
          ((matched_ =
                matched_ ||
                [&] {
                  using spec_elem_t_ =
                      std::remove_cvref_t<decltype(spec_.template get<Is_>())>;
                  if (spec_.template get<Is_>().name_ != name_)
                    return false;
                  if constexpr (std::same_as<spec_elem_t_, flag_opt_t>) {
                    if (has_inline_) {
                      ret.errc_ = errc_t::bad_value;
                      ret.bad_name_ = name_;
                    } else {
                      ret.values_.template get<Is_>() = true;
                    }
                    return true;
                  } else {
                    std::string_view value_{};
                    if (has_inline_) {
                      value_ = inline_value_;
                    } else if (i_ + 1 < n_) {
                      value_ = args_[i_ + 1];
                      ++i_;
                    } else {
                      ret.errc_ = errc_t::missing_value;
                      ret.bad_name_ = name_;
                      return true;
                    }
                    if constexpr (std::same_as<typename spec_elem_t_::value_t,
                                               std::string_view>) {
                      ret.values_.template get<Is_>() = value_;
                    } else {
                      if (!try_from_ascii(value_,
                                          ret.values_.template get<Is_>())) {
                        ret.errc_ = errc_t::bad_value;
                        ret.bad_name_ = name_;
                      }
                    }
                    return true;
                  }
                }()),
           ...);
        }
        (std::make_index_sequence<sizeof...(specs_t_)>{});
        if (ret.errc_ != errc_t::ok) {
          ret.bad_token_ = i_;
          break;
        }
        if (!matched_) {
          ret.errc_ = errc_t::unknown_option;
          ret.bad_token_ = i_;
          ret.bad_name_ = tok_;
          break;
        }
      } else if (!tok_.empty() && '-' == tok_[0]) {
        // only long options are supported : a single dash is a typo ,
        // report it instead of guessing
        ret.errc_ = errc_t::unknown_option;
        ret.bad_token_ = i_;
        ret.bad_name_ = tok_;
        break;
      } else {
        // a bare token : the positionals start here
        ret.rest_begin_ = i_;
        break;
      }
    }
    return ret;
  }

  // ------------------------------------------------------------------
  // the type-safe replacement of ( argc , argv ) . owns an inline token
  // table ( no heap ) : program_ is argv[0] ( or the first token of the
  // fallback string ) , the tokens are the arguments .
  //
  // from_argc_argv ( argc , argv [, fallback] ) : the real command line
  //   ( the fallback string is parsed instead when the shell gave no
  //   arguments -- write it as a constexpr string and prove it with
  //   static_assert ) .
  // from_string ( " prog --opt value " ) : the whole command line as a
  //   string ( constexpr ) ; the first token becomes program_ .
  // ------------------------------------------------------------------
  template <version_t version_v = version_t{},
            uintlen_t capacity_v = default_args_capacity_v>
  struct basic_main_args_t {
    static_assert(capacity_v, "the token capacity must not be zero");

    static constexpr uintlen_t capacity() noexcept { return capacity_v; }
    static constexpr version_t version() noexcept { return version_v; }

    std::string_view program_{};
    cx_args_t<capacity_v> tokens_{};

    MJZ_CX_FN static basic_main_args_t
    from_argc_argv(int argc_, char *const *argv_,
                   std::string_view fallback_ = {}) noexcept {
      basic_main_args_t ret{};
      const bool has_real_args_ = (argc_ > 1) && argv_ && argv_[0];
      if (has_real_args_) {
        ret.program_ = std::string_view{argv_[0]};
        const int end_ = (argc_ > 0) ? argc_ : 0;
        for (int i_ = 1; i_ < end_; ++i_) {
          if (ret.tokens_.count_ >= capacity_v) {
            ret.tokens_.errc_ = errc_t::too_many_args;
            break;
          }
          ret.tokens_.tokens_[ret.tokens_.count_++] =
              std::string_view{argv_[i_] ? argv_[i_] : ""};
        }
        return ret;
      }
      if (!fallback_.empty())
        return from_string(fallback_);
      if ((argc_ >= 1) && argv_ && argv_[0])
        ret.program_ = std::string_view{argv_[0]};
      return ret;
    }

    // constexpr : " prog --opt value " -> { program , { --opt , value } }
    MJZ_CX_FN static basic_main_args_t
    from_string(std::string_view cmdline_) noexcept {
      basic_main_args_t ret{};
      const cx_args_t<capacity_v> all_ = split_args<capacity_v>(cmdline_);
      ret.tokens_.errc_ = all_.errc_;
      if (all_.errc_ != errc_t::ok)
        return ret;
      if (all_.count_) {
        ret.program_ = all_.tokens_[0];
        ret.tokens_.count_ = all_.count_ - 1;
        for (uintlen_t i_ = 1; i_ < all_.count_; ++i_)
          ret.tokens_.tokens_[i_ - 1] = all_.tokens_[i_];
      }
      return ret;
    }

    MJZ_CX_FN uintlen_t size() const noexcept { return tokens_.count_; }
    MJZ_CX_FN bool empty() const noexcept { return tokens_.empty(); }
    MJZ_CX_FN errc_t errc() const noexcept { return tokens_.errc(); }
    MJZ_CX_FN bool ok() const noexcept { return tokens_.ok(); }
    MJZ_CX_FN explicit operator bool() const noexcept { return ok(); }
    MJZ_CX_FN std::string_view program() const noexcept { return program_; }
    MJZ_CX_FN std::string_view operator[](uintlen_t i_) const noexcept {
      asserts(i_ < tokens_.count_);
      return tokens_.tokens_[i_];
    }
    MJZ_CX_ND_FN const std::string_view *begin() const noexcept {
      return tokens_.tokens_;
    }
    MJZ_CX_ND_FN const std::string_view *end() const noexcept {
      return tokens_.tokens_ + tokens_.count_;
    }
    MJZ_CX_FN std::span<const std::string_view> span() const noexcept {
      return tokens_.span();
    }
    MJZ_CX_FN std::span<const std::string_view>
    tail(uintlen_t from_) const noexcept {
      return tokens_.tail(from_);
    }
    // the typed parse against a spec ( see the free parse ( ) )
    template <typename... specs_t_>
    MJZ_CX_ND_FN auto parse(const tuple_t<specs_t_...> &spec_) const noexcept {
      return ::mjz::cmdline_ns::parse(spec_, *this);
    }
  };

  using main_args_t = basic_main_args_t<>;

  // ------------------------------------------------------------------
  // a tiny runtime usage printer ( printf , no allocations ) -- the
  // constexpr side never prints , it reports errc_t .
  // ------------------------------------------------------------------
  template <typename... specs_t_>
  MJZ_NCX_AL_FN void print_usage(const char *program_,
                                 const tuple_t<specs_t_...> &spec_) noexcept {
    if (!program_)
      program_ = "<prog>";
    std::printf("usage : %s [options]\n", program_);
    [&]<uintlen_t... Is_>(std::index_sequence<Is_...>) {
      (([&] {
         using spec_elem_t_ =
             std::remove_cvref_t<decltype(spec_.template get<Is_>())>;
         const std::string_view name_ = spec_.template get<Is_>().name_;
         if constexpr (std::same_as<spec_elem_t_, flag_opt_t>) {
           std::printf("  %.*s\n", int(name_.size()), name_.data());
         } else {
           using value_t_ = typename spec_elem_t_::value_t;
           const auto def_ = spec_.template get<Is_>().default_;
           if constexpr (std::same_as<value_t_, std::string_view>) {
             const char *const def_data_ = def_.data() ? def_.data() : "";
             std::printf("  %.*s <str>   ( default \"%.*s\" )\n",
                         int(name_.size()), name_.data(), int(def_.size()),
                         def_data_);
           } else if constexpr (std::same_as<value_t_, bool>) {
             std::printf("  %.*s <bool>   ( default %s )\n", int(name_.size()),
                         name_.data(), def_ ? "true" : "false");
           } else if constexpr (std::signed_integral<value_t_>) {
             const long long def64_ = static_cast<long long>(def_);
             std::printf("  %.*s <int>   ( default %lld )\n", int(name_.size()),
                         name_.data(), def64_);
           } else {
             const unsigned long long defu64_ =
                 static_cast<unsigned long long>(def_);
             std::printf("  %.*s <uint>   ( default %llu )\n",
                         int(name_.size()), name_.data(), defu64_);
           }
         }
       }()),
       ...);
    }
    (std::make_index_sequence<sizeof...(specs_t_)>{});
  }

  } // namespace cmdline_ns
  using namespace cmdline_ns;
} // namespace mjz

// ------------------------------------------------------------------
// the main ( ) glue : write the entry as a plain function taking the
// type-safe mjz::cmdline_ns::main_args_t instead of ( argc , argv ) ,
// then generate the real main with one of these :
//
//   int my_main ( mjz::cmdline_ns::main_args_t args ) { ... }
//   MJZ_MAIN ( my_main )                       // real argv
//   MJZ_MAIN_OR_DEFAULTS ( my_main , " prog --x 1 " )   // parsed from
//       the constexpr fallback string when the shell gave no arguments
// ------------------------------------------------------------------
#define MJZ_MAIN(fn_name_)                                                     \
  int main(int argc_, char **argv_) {                                          \
    return (fn_name_)(::mjz::cmdline_ns::main_args_t::from_argc_argv(argc_,    \
                                                                     argv_));  \
  }
#define MJZ_MAIN_OR_DEFAULTS(fn_name_, fallback_cmdline_)                      \
  int main(int argc_, char **argv_) {                                          \
    return (fn_name_)(::mjz::cmdline_ns::main_args_t::from_argc_argv(          \
        argc_, argv_, (fallback_cmdline_)));                                   \
  }

#endif // MJZ_SRC_cmdline_base_FILE_
