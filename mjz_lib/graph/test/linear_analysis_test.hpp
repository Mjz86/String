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

// linear_analysis_test.hpp -- RETIRED ( the author 's 65c5119 + f87384b
// asks : " remove all the non member funcions , make the structure look
// like the def_linear_analysis_result_t thingy in the copy.hpp " ) : the
// suite tested the OLD consensus model 's non-member faces (
// compute_linear_analysis * ) and those faces are gone -- the rewrite
// model ( def_linear_analysis_result_t ) lives in the s101 fuzz round +
// its own seats . the file stays ( the empty-file rule ) , the suite
// entry answers 0 .
#ifndef MJZ_SRC_GRAPH_TEST_linear_analysis_test_FILE_
#define MJZ_SRC_GRAPH_TEST_linear_analysis_test_FILE_
#include "../../alllib_import.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns {

inline int run_linear_analysis_test() { return 0; }

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_linear_analysis_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_linear_analysis_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_linear_analysis_test_FILE_
