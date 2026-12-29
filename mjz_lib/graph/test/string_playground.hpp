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
// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from tests/main.hpp +
// tests/main.cpp : the byte_str formatting playground benchmark .
// the body is verbatim ; the changes :
//   * the pre-include forced config defines are DROPPED ( MJZ_WITH_iostream
//     true , MJZ_TEST_MODE_ 0 , MJZ_LOG_NEW_ALLOCATIONS_ 0 ,
//     MJZ_aggregate_tuple_workaround false ) : a header must follow the
//     includer 's configuration ( the lib defaults match those values in
//     plain non - _DEBUG builds anyway ) ;
//   * the interactive std::cin.get ( ) pause at exit is dropped -- a called
//     function must not block on stdin .
// running the test : include this header and call
//   mjz::graph_ns::test_ns::run_string_playground ( )
// NOTE : the benchmarks are heavy ( the 10-million-iteration timer loops )
// -- the playground is NOT part of run_all_graph_tests ( ) .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_string_playground_FILE_
#define MJZ_SRC_GRAPH_TEST_string_playground_FILE_

#include "../../alllib_import.hpp"

namespace used_mjz_ns {
using namespace mjz;
using namespace bstr_ns;
using namespace litteral_ns;
using namespace allocs_ns;
/*
 *this formatting library is not the most optimal
 */
using namespace format_ns;
using namespace fmt_litteral_ns;
using namespace print_ns;

MJZ_FCONSTANT(version_t) version_v{};
struct main_t {
  MJZ_NO_MV_NO_CPY(main_t);
  using str_t = basic_str_t<version_v>;

  MJZ_CX_FN void run() const;
  MJZ_CX_FN main_t() noexcept {
    if (MJZ_NOEXCEPT { run(); }) {
      return;
    }
  }
};
struct scoped_timer_t {
  MJZ_NO_MV_NO_CPY(scoped_timer_t);
  int64_t nanos{};
  uintlen_t count{};
  basic_str_t<version_v> view{nullopt};
  MJZ_CX_FN scoped_timer_t(basic_str_t<version_v> name,
                           uintlen_t count_ = 100000ull) noexcept {
    MJZ_IF_CONSTEVAL { return; }
    view = std::move(name);
    MJZ_IF_CONSTEVAL { count_ = 3; }
    count = count_;
    nanos =
        std::chrono::high_resolution_clock::now().time_since_epoch().count();
  }
  MJZ_CX_FN ~scoped_timer_t() noexcept {
    MJZ_IF_CONSTEVAL { return; }
    nanos -=
        std::chrono::high_resolution_clock::now().time_since_epoch().count();
    nanos = -nanos;
    println("[{}:{}ns]"_fmt, view, double(nanos) / double(count));
  }

  struct iter {
    scoped_timer_t *ptr{};
    uintlen_t i{};
    MJZ_CX_FN auto &operator++() noexcept {
      i++;
      return *this;
    }
    MJZ_CX_FN auto &operator*() noexcept { return *ptr; }
    MJZ_CX_FN bool operator==(uintlen_t count_) const noexcept {
      return count_ == i;
    }
  };

  MJZ_CX_FN auto begin() noexcept { return iter{this, 0}; }
  MJZ_CX_FN uintlen_t end() noexcept { return count; }
  MJZ_CX_FN void no_optimize(auto &&...vals) noexcept {
    MJZ_IF_CONSTEVAL { return; };
    [&]() noexcept { just_do(vals...); }();
  }
};
MJZ_CX_FN void main_t::run() const {
  bool disable_cow{false};
  implace_str_t<version_v> result{};
  str_t s =
      "i am a big massage 0123456789abcdefghijklmnop53666666666666666666666666"_str;
  if (disable_cow) {
    std::ignore = s.as_always_ownerized(true);
  }
  uintlen_t i = s.find("0"_str, 0);
  str_t front_part = s.make_substring(0, i);
  s.remove_prefix(i);
  str_t num = s.make_substring(0, s.find("a"_str));
  std::ignore = num.pop_front();
  std::optional<uintlen_t> val = num.to_integral<uintlen_t>();
  format_to(result, "{}{:s}"_fmt, front_part, std::views::iota(0, 10));
  println("{} num : {} "_fmt, result, val);

  auto fn_do_work = [&](auto &&fn1, auto &&fn2, auto &&fn3, str_t name = ""_str,
                        uintlen_t count = 10000000ull) {
    for (auto &&timer : scoped_timer_t{name, count}) {
      timer.no_optimize(0);
    }
    for (auto &&timer : scoped_timer_t{name + ":mjz"_str, count}) {
      timer.no_optimize(fn1());
    }
    for (auto &&timer : scoped_timer_t{name + ":mmjz"_str, count}) {
      timer.no_optimize(implace_str_t<version_v>(fn1()));
    }

    for (auto &&timer : scoped_timer_t{name + ":nth-omjz"_str, count}) {
      str_t t = fn1();
      t.set_alloc(t.get_alloc(), 0, may_bool_t::no);
      timer.no_optimize(t.as_ownerized(), t);
    }
    for (auto &&timer : scoped_timer_t{name + ":nth-aomjz"_str, count}) {
      str_t t = fn1();
      t.set_alloc(t.get_alloc(), 0, may_bool_t::no);
      timer.no_optimize(t.as_always_ownerized(true), t);
    }
    for (auto &&timer : scoped_timer_t{name + ":omjz"_str, count}) {
      str_t t = fn1();
      timer.no_optimize(t.as_ownerized(), t);
    }
    for (auto &&timer : scoped_timer_t{name + ":aomjz"_str, count}) {
      str_t t = fn1();
      timer.no_optimize(t.as_always_ownerized(true), t);
    }
    for (auto &&timer : scoped_timer_t{name + ":std"_str, count}) {
      timer.no_optimize(fn2());
    }
    for (auto &&timer : scoped_timer_t{name + ":stdv"_str, count}) {
      timer.no_optimize(fn3());
    }
  };

  fn_do_work([]() -> str_t { return ""_str; },
             []() -> std::string { return ""; },
             []() -> std::string_view { return ""; });

  fn_do_work([]() -> str_t { return "hello world"_str; },
             []() -> std::string { return "hello world"; },
             []() -> std::string_view { return "hello world"; },
             "hello world"_str);

  fn_do_work([]() -> str_t { return "long hello world"_str; },
             []() -> std::string { return "long hello world"; },
             []() -> std::string_view { return "long hello world"; },
             "long hello world"_str);
  fn_do_work([]() -> str_t { return "long long hello world"_str; },
             []() -> std::string { return "long long hello world"; },
             []() -> std::string_view { return "long long hello world"; },
             "long long hello world"_str);

  fn_do_work(
      []() -> str_t { return "unsigned long long hello world"_str; },
      []() -> std::string { return "unsigned long long hello world"; },
      []() -> std::string_view { return "unsigned long long hello world"; },
      "unsigned long long hello world"_str);

  fn_do_work(
      []() -> str_t {
        return "std::pair<unsigned long long,unsigned long long> hello hello world"_str;
      },
      []() -> std::string {
        return "std::pair<unsigned long long,unsigned long long> hello world";
      },
      []() -> std::string_view {
        return "std::pair<unsigned long long,unsigned long long> hello world";
      },
      "std::pair<unsigned long long,unsigned long long> hello world"_str);
}
}; // namespace used_mjz_ns

namespace mjz::graph_ns::test_ns {
inline int run_string_playground() {
  /*run both in compiler and runtime to check UB*/
  constexpr used_mjz_ns::main_t code{};
  code.run();
  return 0;
}
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_string_playground(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_string_playground();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_string_playground_FILE_
