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
#ifndef MJZ_SRC_AGENT_E_all_FILE_
#define MJZ_SRC_AGENT_E_all_FILE_
#include "usage_bridgenight.hpp"
#include "usage_dancecard.hpp"
#include "usage_gridfeed.hpp"
#include "usage_nightbus.hpp"

namespace mjz::graph_ns::test_ns {

inline int run_agent_e() {
  int fails = 0;
  fails += run_bridgenight();
  fails += run_dancecard();
  fails += run_nightbus();
  fails += run_gridfeed();
  std::printf("agent_e: 4 puzzles, %d failed\n", fails ? fails : 0);
  return fails ? 1 : 0;
}

} // namespace mjz::graph_ns::test_ns
#endif
