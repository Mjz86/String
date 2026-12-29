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
// THE ONE INCLUDE ( the author 's 1b49d0d ask : " put all the 3
// includes that the graph lib has to one , and include it in the
// PCHs " ) . the graph lib 's three include faces in ONE header :
//   1. import_std_.hpp   -- the std face ,
//   2. ../alllib.hpp     -- the graph lib aggregate ,
//   3. ../opt/alllib.hpp -- the opt half ( rides inside 2 too ;
//                           explicit here per the ask ) .
// the PCH ( graph/test/CMakeLists.txt : pch_foundation ) precompiles
// exactly this one header ONCE and every generated TU rides it --
// the heavy shared parse is paid once , every TU adds only its own
// file 's parse + its own instantiation ( the author 's dd96ef2 ask :
// " the goal is to reduce the load of one monolitic TU ... so a
// compile wouldnt OOM " ) .
//
// NOT in here on purpose : the graph test aggregate
// ( graph/test/alllib.hpp ) . a whole-world pch was measured on the
// 7-GB box -- every rider TU paid the whole world 's AST on top of
// its own instantiation ( the heavy suites peaked at 4.3 GB resident
// , the -j2 fleet crawled ~5 min per pair ) . the lib-only pch is
// the proven -j2 face ; a wrapper TU sees the lib precompiled and
// parses only its own seat / suite / user file .
//
// a plain  #include "mjz_lib/graph/test/pch_all.hpp"  sees the std +
// the whole graph lib ( the opt half included ) .
// ------------------------------------------------------------------
#ifndef MJZ_SRC_GRAPH_TEST_pch_all_FILE_
#define MJZ_SRC_GRAPH_TEST_pch_all_FILE_

#include "../../import_std_.hpp"

#include "../alllib.hpp"
#include "../opt/alllib.hpp"

#endif // MJZ_SRC_GRAPH_TEST_pch_all_FILE_
