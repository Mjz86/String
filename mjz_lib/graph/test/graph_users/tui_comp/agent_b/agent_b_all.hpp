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
#ifndef MJZ_SRC_TUI_COMP_agent_b_all_FILE_
#define MJZ_SRC_TUI_COMP_agent_b_all_FILE_
#include "agent_b_common.hpp"
#include "usage_bfdom.hpp"
#include "usage_livepulse.hpp"
#include "usage_phiforge.hpp"
#include "usage_vncost.hpp"
namespace mjz::graph_ns::test_ns {
inline int run_agent_b() {
  int rc = 0;
  rc |= run_bfdom();
  rc |= run_phiforge();
  rc |= run_vncost();
  rc |= run_livepulse();
  std::printf("agent_b: 4 projects, %s\n",
              rc == 0 ? "all green" : "FAILURES PRESENT");
  return rc;
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_COMP_agent_b_all_FILE_
