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
// the aggregate of the graph lib test headers .
//
// running the whole suite is just including this header and calling
//   mjz::graph_ns::test_ns::run_all_graph_tests ( )
// ( returns the number of failed suites -- 0 = everything passed ) .
// it runs the deterministic battery ( ssa , csr transform , div magic ,
// ssa destruct , ssa opt , the opt kernels , the instantiate gate , uvec ,
// the named edge graph + csr accessors , the graph kernel families )
// plus the two standalone probes ( the deps family , the scc order ) .
//
// NOT part of run_all_graph_tests ( campaigns / benchmarks , not pass-fail
// gates ) :
//   mjz::graph_ns::test_ns::run_graph_fuzz ( iters , seed , quiet , seconds )
//     -- the 30-section fuzz harness ( also takes argc / argv verbatim ) ;
//   mjz::graph_ns::test_ns::run_graph_test_pipeline ( iters , seeds ,
//     base , quiet ) -- THE SIMPLE TESTING PIPELINE ( pipeline.hpp , the
//     author 's ask : one face that runs the whole testing in order --
//     the battery above , then K fuzz windows , ONE verdict ; also
//     argc / argv ) ;
//   mjz::graph_ns::test_ns::run_aes_test ( iters , seed , quiet , seconds )
//     -- the standalone AES-256 KAT + OpenSSL differential ( also argc /
//        argv ) ; its own TU ( scripts/aes_runner.cpp , -lcrypto ) , never
//        part of this battery : the aggregate stays OpenSSL-free ;
//   mjz::graph_ns::test_ns::run_string_playground ( )
//     -- the heavy byte_str formatting benchmark playground .
//
// each header is also usable on its own : include just the one you want
// and call its run function .

#ifndef MJZ_SRC_GRAPH_TEST_alllib_FILE_
#define MJZ_SRC_GRAPH_TEST_alllib_FILE_

#if __has_include("ssa_pipeline.hpp")
#include "ssa_pipeline.hpp"
#endif
#if __has_include("ssa_test.hpp")
#include "ssa_test.hpp"
#endif
#if __has_include("csr_transform_test.hpp")
#include "csr_transform_test.hpp"
#endif
#if __has_include("div_magic_test.hpp")
#include "div_magic_test.hpp"
#endif
#if __has_include("ssa_destruct_test.hpp")
#include "ssa_destruct_test.hpp"
#endif
#if __has_include("ssa_unpack_test.hpp")
#include "ssa_unpack_test.hpp"
#endif
#if __has_include("ssa_opt_test.hpp")
#include "ssa_opt_test.hpp"
#endif
#if __has_include("opt_kernels_test.hpp")
#include "opt_kernels_test.hpp"
#endif
#if __has_include("instantiate_check.hpp")
#include "instantiate_check.hpp"
#endif
#if __has_include("named_edge_test.hpp")
#include "named_edge_test.hpp"
#endif
#if __has_include("graph_kernels_test.hpp")
#include "graph_kernels_test.hpp"
#endif
#if __has_include("uvec_test.hpp")
#include "uvec_test.hpp"
#endif
#if __has_include("linear_analysis_test.hpp")
#include "linear_analysis_test.hpp"
#endif
#if __has_include("lca_test.hpp")
#include "lca_test.hpp"
#endif
#if __has_include("ring_test.hpp")
#include "ring_test.hpp"
#endif
#if __has_include("graph_fuzz.hpp")
#include "graph_fuzz.hpp"
#endif
#if __has_include("deps_family_probe.hpp")
#include "deps_family_probe.hpp"
#endif
#if __has_include("scc_order_probe.hpp")
#include "scc_order_probe.hpp"
#endif
#if __has_include("string_playground.hpp")
#include "string_playground.hpp"
#endif
#if __has_include("graph_user.hpp")
#include "graph_user.hpp"
#endif
#if __has_include("graph_users.hpp")
#include "graph_users.hpp"
#endif

namespace mjz::graph_ns::test_ns {

// returns the number of FAILED suites ( 0 = everything passed ) .
inline int run_all_graph_tests() {
  struct suite_t {
    const char *name;
    int (*run)();
  };
  const suite_t suites[] = {
      {"ssa_test", [] { return run_ssa_test(); }},
      {"csr_transform_test", [] { return run_csr_transform_test(); }},
      {"div_magic_test", [] { return run_div_magic_test(); }},
      {"ssa_destruct_test", [] { return run_ssa_destruct_test(); }},
      {"ssa_unpack_test", [] { return run_ssa_unpack_test(); }},
      {"ssa_opt_test", [] { return run_ssa_opt_test(); }},
      {"opt_kernels_test", [] { return run_opt_kernels_test(); }},
      {"instantiate_check", [] { return run_instantiate_check(); }},
      {"named_edge_test", [] { return run_named_edge_test(); }},
      {"graph_kernels_test", [] { return run_graph_kernels_test(); }},
      {"uvec_test", [] { return run_uvec_test(); }},
      {"linear_analysis_test", [] { return run_linear_analysis_test(); }},
      {"lca_test", [] { return run_lca_test(); }},
      {"ring_test", [] { return run_ring_test(); }},
      {"deps_family_probe", [] { return run_deps_family_probe(); }},
      {"scc_order_probe", [] { return run_scc_order_probe(); }},
      {"graph_user", [] { return run_graph_user(true); }},
      {"graph_users", [] { return run_graph_users_suite(); }},
  };
  int failed = 0;
  for (const suite_t &s : suites) {
    const int r = s.run();
    if (r) {
      failed++;
      std::printf("graph tests : SUITE FAILED : %s\n", s.name);
    }
  }
  std::printf("graph tests : %zu suites , %d failed\n",
              sizeof(suites) / sizeof(suites[0]), failed);
  return failed;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_alllib(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_all_graph_tests();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_alllib_FILE_
