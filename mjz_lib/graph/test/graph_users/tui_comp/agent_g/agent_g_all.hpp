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
#ifndef MJZ_SRC_USAGE_agent_g_all_FILE_
#define MJZ_SRC_USAGE_agent_g_all_FILE_
#include "usage_domcrypt.hpp"
#include "usage_loopgp.hpp"
#include "usage_ringfeud.hpp"
#include "usage_stonegaze.hpp"

namespace mjz::graph_ns::test_ns {

// the agent_g aggregate : the compiler-arcade hybrids -- the dominator
// dungeon , the loop-race grand prix , the register-ring feud and the
// constification siege , four games over four families .
inline int run_agent_g() {
  int failed = 0;
  failed += run_domcrypt();
  failed += run_loopgp();
  failed += run_ringfeud();
  failed += run_stonegaze();
  std::printf("agent_g: 4 projects, %d failed\n", failed);
  return failed;
}

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_USAGE_agent_g_all_FILE_
