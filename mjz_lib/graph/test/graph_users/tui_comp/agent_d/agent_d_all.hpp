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
#ifndef MJZ_SRC_TUI_AGENT_D_all_FILE_
#define MJZ_SRC_TUI_AGENT_D_all_FILE_
#include "agent_d_common.hpp"
#include "usage_aqueduct.hpp"
#include "usage_panicfall.hpp"
#include "usage_stormgrid.hpp"
#include "usage_waferline.hpp"
//
namespace mjz::graph_ns::test_ns {

/* the aggregate gate : every run in the pinned order , one ledger line
   at the end ( "agent_d: 4 projects, 0 failed" -- the judge 's one line ) . */
inline int run_agent_d() {
  uintlen_t failed_projects{};
  failed_projects += uintlen_t(run_stormgrid() != 0);
  failed_projects += uintlen_t(run_waferline() != 0);
  failed_projects += uintlen_t(run_aqueduct() != 0);
  failed_projects += uintlen_t(run_panicfall() != 0);
  const uintlen_t project_count = 4;
  std::printf("agent_d: %llu projects, %llu failed\n",
              (unsigned long long)project_count,
              (unsigned long long)failed_projects);
  return int(failed_projects);
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_AGENT_D_all_FILE_
