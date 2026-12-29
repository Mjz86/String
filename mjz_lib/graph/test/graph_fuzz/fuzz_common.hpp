/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// the shared harness of the fuzz campaign : the counters , the
// fail ( ) reporter , the ubsan gate , the state enum of the deps
// family drivers and the division magic fuzzer ( the fuzzer 's
// own / and % ) . a standalone header since the independence
// round -- it includes the ssa pipeline harness itself .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_common_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_common_FILE_

// the author 's 543a209 ask : the fuzz lanes default the lib 's debug
// seat + the std lib 's bounds checks ON , guarded the lib 's own way (
// the aggregate TU defines the same pair before its first include -- a
// standalone round compile pulls THIS copy ) .
#ifndef MJZ_IN_DEBUG_MODE
#define MJZ_IN_DEBUG_MODE 1
#endif
#ifndef _GLIBCXX_ASSERTIONS
#define _GLIBCXX_ASSERTIONS 1
#endif

#include "../ssa_pipeline.hpp"

// the windows lane : CaptureStackBackTrace ( winbase.h ) under the
// lean include -- NOMINMAX keeps minwindef.h 's function-like min/max
// out , WIN32_LEAN_AND_MEAN keeps rpc.h 's rpcndr.h ( and its
// #define small char ) out . every family header includes THIS file
// first , so the whole fuzz aggregate parses macro-clean .
#if defined(__has_include)
#if __has_include(<execinfo.h>)
#include <execinfo.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#else
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#endif

// the pollution sweep : windef.h still defines the ( empty ) far and
// near tokens regardless of NOMINMAX , and a user TU may have pulled
// a full windows.h in before this point . the undefs are no-ops on
// clean platforms , and on the polluted ones they hand the identifiers
// ( std::min , std::max , the local ` small ` of s25/s37 , the ` far `
// of s123/usage_hubfinder ) back to the compiler . the families below
// parse macro-clean either way .
#undef min
#undef max
#undef far
#undef near
#undef small

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
// THE OPT HOIST ( the 49th round ) : the monolith compiled the
// ported-family seats ( s10a / s14 / s16 / s20 / s21 / s48-s51 /
// s61-s63 / ... ) through s52 's own namespace-scope
// ` using namespace mjz::graph_ns::opt_ns ; ` leaking to every later
// include -- the per-seat TUs ( the 1b49d0d ask ) each include only
// the harness , so the hoist rides HERE now : every seat sees the
// opt kernels exactly as the monolith did .
using namespace mjz::graph_ns::opt_ns;

static uint64_t g_checks = 0;
static uint64_t g_fails = 0;
static bool g_quiet = false;
// the dump gates are command-line flags of the fuzz driver now
// ( --dump / --dump-cd in run_graph_fuzz 's typed option spec ) , set
// once by the driver before the campaign -- no env vars anywhere .
static bool g_dump = false;
static bool g_dump_cd = false;

// the author 's 05fec20 ask : the stacktrace handler installed by the
// fuzz harness itself -- the lib 's panic slot + the std lib 's
// bounds-abort signal BOTH caught , the backtrace printed WITHOUT
// std::stacktrace ( the link-flag-less portable routes : glibc execinfo
// on the linux/clang/gcc lanes , CaptureStackBackTrace on the MSVC
// lane -- the raw frames print + name-resolve offline ) , then the
// exit 77 . the handler makes every firing assert + every bounds
// violation NAME ITSELF in the fuzz logs .
inline void print_frames_(const char *why) noexcept {
  std::fflush(stdout);
#if defined(__has_include)
#if __has_include(<execinfo.h>)
  void *frames_[64]{};
  const int n_ = backtrace(frames_, 64);
  std::printf("%s ( %d frames ) :\n", why, n_);
  backtrace_symbols_fd(frames_, n_, 1);
#elif defined(_WIN32)
  void *frames_[64]{};
  const int n_ = CaptureStackBackTrace(0, 64, frames_, nullptr);
  std::printf("%s ( %d frames , raw -- resolve offline ) :\n", why, n_);
  for (int i_ = 0; i_ < n_; ++i_)
    std::printf("  [%d] %p\n", i_, frames_[i_]);
#else
  std::printf("%s ( no portable backtrace on this platform )\n", why);
#endif
#else
  std::printf("%s ( no portable backtrace on this platform )\n", why);
#endif
  std::fflush(stdout);
  std::_Exit(77);
}
inline void fuzz_panic_handler_() noexcept {
  print_frames_("PANIC-TRACE ( the lib 's firing assert )");
}
inline void fuzz_abort_handler_(int) noexcept {
  print_frames_("ABORT-TRACE ( the std lib 's bounds check )");
}
inline void install_fuzz_panic_handlers_() noexcept {
  std::signal(SIGABRT, fuzz_abort_handler_);
  mjz::mjz_assert_t::panic_handle_fn_ptr().store(&fuzz_panic_handler_);
}

// the directed state space for the deps family drivers : the three
// state client enum with the invalid cap ( namespace scope — a
// function local enum template argument has no linkage ) .
enum class fuzz_dst_e : uint8_t { s0, s1, s2, max_invalid_v };

// the lib 's constexpr format machinery does not compile under gcc 's
// -fsanitize=undefined ( constant evaluation of the format parser goes
// non constant there ) , so the dot printer section ( the only section
// that formats through the lib ) is skipped under a ubsan build . asan
// only and the plain builds run it .
// the __has_feature probe keeps its own guarded nest ( the memories.hpp
// __has_builtin idiom ) : the msvc traditional preprocessor does not
// short-circuit #if expressions , so the function-like call never sits
// on a line an msvc build evaluates ( C1012 otherwise ) .
#if defined(__SANITIZE_UNDEFINED__)
#define MJZ_FUZZ_UBSAN_ 1
#elif defined(__has_feature)
#if __has_feature(undefined_behavior_sanitizer)
#define MJZ_FUZZ_UBSAN_ 1
#else
#define MJZ_FUZZ_UBSAN_ 0
#endif
#else
#define MJZ_FUZZ_UBSAN_ 0
#endif

static void fail(const char *what, uint64_t seed) {
  g_fails++;
  std::printf("FUZZ FAIL [%s] seed %llu\n", what, (unsigned long long)seed);
}

// ---------- the division magic as the fuzzer 's own / and % ----------
struct div_magic_fuzzer_t {
  uint64_t checked = 0;
  uint64_t failed = 0;
  uint64_t mod(uint64_t x, uint64_t d, uint64_t seed) {
    if (!d)
      return 0;
    auto magic = make_division_magic<version_t{}, 64>(~uint64_t(0), d);
    using wide = typename decltype(magic)::wide_uint_t;
    const wide prod = wide(x) * magic.magic_multiplier;
    const wide rem =
        ((prod & ((wide(1) << magic.fraction_shift) - wide(1))) * wide(d)) >>
        magic.fraction_shift;
    const uint64_t r = uint64_t(rem);
    const uint64_t q = uint64_t(prod >> magic.fraction_shift);
    checked += 2;
    if (r != x % d || q != x / d) {
      failed++;
      fail("div-magic-mod", seed);
    }
    return r;
  }
  uint64_t div_q_only(uint64_t x, uint64_t d, uint64_t seed) {
    if (!d)
      return 0;
    auto magic = make_division_magic<version_t{}, 64>(~uint64_t(0), d, true,
                                                      uint64_t(0), true);
    using wide = typename decltype(magic)::wide_uint_t;
    const wide prod =
        wide(x >> magic.dividend_pre_shift) * magic.magic_multiplier;
    const uint64_t q =
        uint64_t(prod >> (magic.fraction_shift - magic.dividend_pre_shift));
    checked++;
    if (q != x / d) {
      failed++;
      fail("div-magic-q-only", seed);
    }
    return q;
  }
};
static div_magic_fuzzer_t g_div{};

// the wide integer checks ( the lib 's own unsigned integers ) :
// quotient-only magic vs the lib 's own long division operator .
// MJZ_MAYBE_UNUSED : the per-seat TUs ( the 1b49d0d ask ) include the
// whole harness but use only their own draws -- the shared statics
// would warn -Wunused-function in every other seat 's TU .
MJZ_MAYBE_UNUSED static void fuzz_wide_division(std::mt19937_64 &rng,
                                                uint64_t seed) {
  if (g_div.mod(rng(), 2, seed) == 0) {
    using U = uintN_t<version_t{}, 128>;
    U x{};
    U d{};
    for (int w = 0; w < 2; ++w) {
      x.nth_word(w) = rng();
      d.nth_word(w) = rng();
    }
    if (d == U{})
      d = d + U(1);
    x = x % d + U(1);
    auto magic = make_division_magic<version_t{}, 128>(x, d, true, U(0), true);
    using W = typename decltype(magic)::wide_uint_t;
    const W prod = W(x >> magic.dividend_pre_shift) * magic.magic_multiplier;
    const W q = prod >> (magic.fraction_shift - magic.dividend_pre_shift);
    g_div.checked++;
    if (U(q) != x / d)
      fail("uint128-q-only", seed);
  } else {
    using U = uintN_t<version_t{}, 256>;
    U x{};
    U d{};
    for (int w = 0; w < 4; ++w) {
      x.nth_word(w) = rng();
      d.nth_word(w) = rng();
    }
    if (d == U{})
      d = d + U(1);
    x = x % d + U(1);
    auto magic = make_division_magic<version_t{}, 256>(x, d, true, U(0), true);
    using W = typename decltype(magic)::wide_uint_t;
    const W prod = W(x >> magic.dividend_pre_shift) * magic.magic_multiplier;
    const W q = prod >> (magic.fraction_shift - magic.dividend_pre_shift);
    g_div.checked++;
    if (U(q) != x / d)
      fail("uint256-q-only", seed);
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
