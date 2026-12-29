// test.cpp -- THE ONE-COMMAND DOOR ( the author 's own driver , his
// box 's build line , kept verbatim ) :
//
//   clang++ -std=c++2a -O2 -g -fprebuilt-module-path=build \
//     -fconstexpr-steps=55555555 -march=native -Wall -Wextra -Walloca \
//     -Wcast-align -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor \
//     -Wdouble-promotion -Wenum-conversion -Wfloat-equal -Wformat-signedness \
//     -Wformat=2 -Wmismatched-tags -Wmultichar -Wnon-virtual-dtor \
//     -Woverloaded-virtual -Wpointer-arith -Wrange-loop-construct -Wshadow \
//     -Wuninitialized -Wvla -Wwrite-strings -Wsign-conversion \
//     -Wdelete-non-virtual-dtor -ferror-limit=30 -stdlib=libc++ -lstdc++ \
//     libtest/test.cpp -o libtest/test.exe
//
// ( the g++ spell on the other box : -fconstexpr-steps is clang-only ,
//   g++ rides -fconstexpr-ops-limit ; -ferror-limit is -fmax-errors ;
//   the -stdlib faces drop -- the repo builds on either stdlib . )
//
// WHAT RIDES ( " make sure this has all the tests " -- the audit ) :
//   run_all_graph_tests() = the WHOLE graph battery , 18 suites :
//     ssa_test , csr_transform_test , div_magic_test , ssa_destruct_test ,
//     ssa_unpack_test , ssa_opt_test , opt_kernels_test , instantiate_check ,
//     named_edge_test , graph_kernels_test , uvec_test ,
//     linear_analysis_test , lca_test , ring_test , deps_family_probe ,
//     scc_order_probe , graph_user ( the guided tour ) ,
//     graph_users ( the 61-program users suite )
//   + run_graph_fuzz(argc,argv) = the 156-seat fuzz campaign ( the
//     monolith 's byte-identical stream ; --iters/--seconds/--seed/
//     --quiet/--dump/--dump-cd the command line , 200 iters default ) .
//   the fuzz lanes run DEBUG + BOUNDS ON ( graph_fuzz.hpp 's own
//   #ifndef arms -- a firing assert is a find , never noise ) .
//
// WHAT STAYS OUT ( the repo 's own aggregate contract , on purpose ) :
//   aes_test -- the -lcrypto door ( this TU stays OpenSSL-free : add
//     -lcrypto + the aes include for the AES KAT + OpenSSL differential ) ;
//   minijz_compiler / optz_compiler -- the compiler batteries , their
//     own doors ( minijz 's REPL takes a file arg , the self-test is
//     run_minijz_compiler_test -- +2 heavy template worlds this box 's
//     one-TU -O2 face does not need ) ;
//   test_users/ ( the mjz::users_ns demos ) -- the OTHER namespace 's
//     suite , its own aggregate door ( + the 49th session 's rot
//     ledger : slotcar 's dead pool face -- documented , the author 's
//     call ) ;
//   string_playground / linear_analysis_perf / tui_frames / the comp
//   fleets -- benchmarks + showcases , not pass-fail gates .
//
// the exit contract : 0 = the battery + the fuzz both clean ; 1 = a
// suite or a fuzz check failed . the battery failing SKIPS the fuzz .
#define _CRT_SECURE_NO_WARNINGS
#include "../mjz_lib/alllib_import.hpp"

MJZ_DISABLE_ALL_WANINGS_START_;
#include "../mjz_lib/graph/test/alllib.hpp"
MJZ_DISABLE_ALL_WANINGS_END_;

#include <cstdio>
int main(int argc, char **argv) {
  const int battery = ::mjz::graph_ns::test_ns::run_all_graph_tests();
  if (battery) {
    std::printf("graph battery : %d suites FAILED , fuzz skipped\n", battery);
    return 1;
  }
  const int fuzz = ::mjz::graph_ns::test_ns::run_graph_fuzz(argc, argv);
  std::printf("battery=%d fuzz=%d\n", battery, fuzz);
  return (battery == 0 && fuzz == 0) ? 0 : 1;
}
