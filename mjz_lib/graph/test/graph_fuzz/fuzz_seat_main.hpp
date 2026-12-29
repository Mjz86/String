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
// THE PER-SEAT DRIVER ( the author 's 1b49d0d ask : a TU per fuzz
// file ) . every fuzz seat file carries its NORMALIZED MAIN --
//   int run_{RELATIVE_TO_GRAPH_FILENAME}(int argc, char **argv)
// ( the path relative to mjz_lib/graph , _ being / ) -- and that
// entry calls run_fuzz_seat_main below with a lambda that replays
// the seat 's own call context ( the plain seats just forward the
// state ; the round seats rebuild their round 's shared graph , the
// s10b pair reruns its s10a producer ) .
//
// the command line + the iteration shape stay the monolith 's
// verbatim ( --iters 200 / --seconds / --seed / --quiet / --dump /
// --dump-cd , the counters + the panic handlers + the div magic
// reset , the per-iteration board exactly as fuzz_iteration 's
// prologue builds it ) . the difference : the per-iteration body
// calls ONE seat -- the seat the including file owns -- so a seat
// binary answers its own differential on fresh boards while the
// monolith ( graph_fuzz.hpp , the fuzz_cli target ) keeps the
// byte-identical campaign .
// ------------------------------------------------------------------
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_fuzz_seat_main_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_fuzz_seat_main_FILE_

#include "../cmdline.hpp"
#include "fuzz_common.hpp"
#include "fuzz_state.hpp"

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {

// seat : a callable taking (fuzz_ns::fuzz_state_t &) -- the entry 's
// lambda . returns the process exit code ( 0 pass , 1 fails , 2 the
// bad command line ) .
template <class Seat>
inline int run_fuzz_seat_main(int argc, char **argv, const char *name,
                              Seat &&seat) {
  fuzz_ns::g_checks = 0;
  fuzz_ns::g_fails = 0;
  fuzz_ns::g_quiet = false;
  fuzz_ns::g_div = fuzz_ns::div_magic_fuzzer_t{};
  fuzz_ns::g_dump = false;
  fuzz_ns::g_dump_cd = false;
  // the author 's 05fec20 ask rides every campaign : the lib 's panic
  // slot + the bounds-abort signal ( the firing seats name themselves )
  fuzz_ns::install_fuzz_panic_handlers_();
  // the monolith 's own typed spec , verbatim .
  constexpr auto spec =
      ::mjz::tuple_t{::mjz::cmdline_ns::val_opt_t{"--iters", uint64_t(200)},
                     ::mjz::cmdline_ns::val_opt_t{"--seconds", uint64_t(0)},
                     ::mjz::cmdline_ns::val_opt_t{"--seed", uint64_t(0)},
                     ::mjz::cmdline_ns::flag_opt_t{"--quiet"},
                     ::mjz::cmdline_ns::flag_opt_t{"--dump"},
                     ::mjz::cmdline_ns::flag_opt_t{"--dump-cd"}};
  const auto parsed =
      ::mjz::cmdline_ns::main_args_t::from_argc_argv(argc, argv).parse(spec);
  if (!parsed) {
    std::printf("graph fuzz : bad command line ( token %llu : '%.*s' : %s )\n",
                (unsigned long long)parsed.bad_token_,
                int(parsed.bad_name_.size()), parsed.bad_name_.data(),
                ::mjz::cmdline_ns::errc_message(parsed.errc()).data());
    ::mjz::cmdline_ns::print_usage(name, spec);
    return 2;
  }
  const auto [iters, seconds, seed_opt, quiet, dump, dump_cd] = parsed.values_;
  fuzz_ns::g_quiet = quiet;
  fuzz_ns::g_dump = dump;
  fuzz_ns::g_dump_cd = dump_cd;
  uint64_t seed = seed_opt;
  if (!seed)
    seed =
        uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()) &
        ~uint64_t(0xf);
  std::printf("graph fuzz seat %s : seed %llu , iters %llu%s%s\n", name,
              (unsigned long long)seed, (unsigned long long)iters,
              seconds ? " ( or time limit )" : "",
              fuzz_ns::g_dump || fuzz_ns::g_dump_cd ? " ( dumps on )" : "");
  const auto t0 = std::chrono::steady_clock::now();
  uint64_t done = 0;
  std::mt19937_64 rng(seed);
  for (uint64_t i = 0; i < iters; ++i) {
    // the board , exactly as fuzz_iteration 's prologue builds it .
    std::printf("  [cfg %s]\n", name);
    const uint64_t iter_seed = seed * 1000003ull + i;
    fuzz_ns::fuzz_state_t st{rng, iter_seed};
    st.c = fuzz_ns::make_random_cfg(rng, iter_seed);
    st.n = st.c.func.node_count;
    st.first_entry = st.c.entries.empty() ? 0 : st.c.entries.front();
    seat(st);
    done++;
    if (seconds && std::chrono::duration_cast<std::chrono::seconds>(
                       std::chrono::steady_clock::now() - t0)
                           .count() >= int64_t(seconds))
      break;
    if (!fuzz_ns::g_quiet && (done % 50) == 0)
      std::printf("  iter %llu : %llu checks , %llu fails\n",
                  (unsigned long long)done,
                  (unsigned long long)fuzz_ns::g_checks,
                  (unsigned long long)fuzz_ns::g_fails);
  }
  std::printf("graph fuzz seat %s done : %llu iterations , %llu checks , %llu "
              "fails , div magic %llu checks / %llu fails\n",
              name, (unsigned long long)done,
              (unsigned long long)fuzz_ns::g_checks,
              (unsigned long long)fuzz_ns::g_fails,
              (unsigned long long)fuzz_ns::g_div.checked,
              (unsigned long long)fuzz_ns::g_div.failed);
  return fuzz_ns::g_fails ? 1 : 0;
}

} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_fuzz_seat_main_FILE_
