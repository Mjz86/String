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
// THE SIMPLE TESTING PIPELINE of the graph lib ( the author 's ask ,
// his own re-read : " by pipeline in test i meant a testing of the
// graph lib " ) -- ONE face that runs the whole runtime testing in
// order :
//   the deterministic battery ( the 12 suites , run_all_graph_tests )
//   -> the fuzz windows ( K seeds x N iterations each , every window
//      a fresh seed ) -> ONE combined verdict .
// the build-time gates ( the strict face , the ASAN focused TU , the
// coverage build ) ride the box protocol -- they need different
// compiler flags and stay OUT of a header pipeline ; the AES TU stays
// out by its own contract ( the -lcrypto link keeps the battery and
// this pipeline OpenSSL-free ) .
// the knobs ride the cmdline face ( the same typed spec the fuzz
// main parses ) : --iters N ( default 60 ) , --seeds K ( default 4 )
// , --seed BASE ( the window seeds derive BASE + k * 1000003 , the
// house derivation ) , --quiet . the plain-call form carries the
// same knobs as values .
#ifndef MJZ_SRC_GRAPH_TEST_pipeline_FILE_
#define MJZ_SRC_GRAPH_TEST_pipeline_FILE_

#include "alllib.hpp"
#include "cmdline.hpp"
#include "graph_fuzz.hpp"

namespace mjz::graph_ns::test_ns {

// the plain-call form : the knobs as values ( the defaults mirror
// the standing gate -- 4 windows x 60 iterations ) .
inline int run_graph_test_pipeline(uint64_t iters_ = 60, uint64_t seeds_ = 4,
                                   uint64_t seed_base_ = 42,
                                   bool quiet_ = false) {
  int failed{};
  std::printf("graph test pipeline : battery\n");
  const int battery = run_all_graph_tests();
  failed += battery != 0;
  std::printf("graph test pipeline : fuzz ( %llu windows x %llu iters "
              "off base %llu )\n",
              (unsigned long long)seeds_, (unsigned long long)iters_,
              (unsigned long long)seed_base_);
  for (uint64_t k = 0; k < seeds_; ++k) {
    const uint64_t seed = seed_base_ + k * 1000003ull;
    const int window = run_graph_fuzz(iters_, seed, quiet_);
    failed += window != 0;
    if (window)
      std::printf("graph test pipeline : WINDOW FAILED : seed %llu\n",
                  (unsigned long long)seed);
  }
  if (failed) {
    std::printf("graph test pipeline : FAILED ( %d failing stages )\n", failed);
    return 1;
  }
  std::printf("graph test pipeline : PASSED ( battery + %llu fuzz "
              "windows clean )\n",
              (unsigned long long)seeds_);
  return 0;
}

// the argv form : the knobs parsed by the cmdline face -- the same
// typed-spec machinery the fuzz main uses .
inline int run_graph_test_pipeline(int argc, char **argv) {
  constexpr auto spec =
      ::mjz::tuple_t{::mjz::cmdline_ns::val_opt_t{"--iters", uint64_t(60)},
                     ::mjz::cmdline_ns::val_opt_t{"--seeds", uint64_t(4)},
                     ::mjz::cmdline_ns::val_opt_t{"--seed", uint64_t(42)},
                     ::mjz::cmdline_ns::flag_opt_t{"--quiet"}};
  const ::mjz::cmdline_ns::main_args_t args =
      ::mjz::cmdline_ns::main_args_t::from_argc_argv(argc, argv);
  const auto parsed = args.parse(spec);
  if (!parsed) {
    std::printf("graph test pipeline : bad command line ( token %llu : "
                "'%.*s' : %s )\n",
                (unsigned long long)parsed.bad_token_,
                int(parsed.bad_name_.size()), parsed.bad_name_.data(),
                ::mjz::cmdline_ns::errc_message(parsed.errc()).data());
    ::mjz::cmdline_ns::print_usage("graph_test_pipeline", spec);
    return 2;
  }
  const auto [iters, seeds, seed_base, quiet] = parsed.values_;
  return run_graph_test_pipeline(iters, seeds, seed_base, quiet);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_pipeline(int argc, char **argv) {
  return run_graph_test_pipeline(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_pipeline_FILE_
