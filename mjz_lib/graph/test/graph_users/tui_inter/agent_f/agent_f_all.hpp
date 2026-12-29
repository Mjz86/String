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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_agent_f_all_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_agent_f_all_FILE_
#include "usage_cipherloom.hpp"
#include "usage_gramfold.hpp"
#include "usage_keylattice.hpp"
#include "usage_wordloom.hpp"

namespace mjz::graph_ns::test_ns {

// the four TEXT-WORKBENCH faces , one per graph family :
//   keylattice  ( graph/search_depth_first.hpp -- the edit-distance
//                 lattice walker , typed query re-prices the cell DAG )
//   gramfold    ( graph/fold.hpp -- the n-gram match desk , the typed
//                 pattern re-folds the corpus windows )
//   wordloom    ( graph/toposort_acyclic.hpp -- the sentence-assembly
//                 constraint desk , typed precedence re-sorts the bag )
//   cipherloom  ( graph/scc_analysis.hpp -- the substitution-cipher
//                 bench , every binding re-runs the key 's SCC orbits )
inline int run_keylattice() noexcept {
  return int(run_keylattice_facts() ? 0 : 1) |
         run_keylattice_selffuzz(10000ULL, 0x6b65796c31ULL);
}

inline int run_gramfold() noexcept {
  return int(run_gramfold_facts() ? 0 : 1) |
         run_gramfold_selffuzz(10000ULL, 0x6772616d3166ULL);
}

inline int run_wordloom() noexcept {
  return int(run_wordloom_facts() ? 0 : 1) |
         run_wordloom_selffuzz(10000ULL, 0x776f726431ULL);
}

inline int run_cipherloom() noexcept {
  return int(run_cipherloom_facts() ? 0 : 1) |
         run_cipherloom_selffuzz(10000ULL, 0x6369706831ULL);
}

inline int run_tui_inter_agent_f() noexcept {
  int failed = 0;
  const int key = run_keylattice();
  std::printf("agent_f: keylattice ( depth-first ) ... %s\n",
              key ? "FAIL" : "ok");
  failed |= key;
  const int gram = run_gramfold();
  std::printf("agent_f: gramfold ( fold ) ... %s\n", gram ? "FAIL" : "ok");
  failed |= gram;
  const int loom = run_wordloom();
  std::printf("agent_f: wordloom ( toposort ) ... %s\n", loom ? "FAIL" : "ok");
  failed |= loom;
  const int cipher = run_cipherloom();
  std::printf("agent_f: cipherloom ( scc ) ... %s\n", cipher ? "FAIL" : "ok");
  failed |= cipher;
  std::printf("agent_f: 4 projects ( keylattice , gramfold , wordloom , "
              "cipherloom ) , %s\n",
              failed ? "FAILED" : "all green");
  return failed;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_f_agent_f_all(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_keylattice();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_agent_f_all_FILE_
