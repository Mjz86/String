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
#ifndef MJZ_TUICOMP_agent_a_all_FILE_
#define MJZ_TUICOMP_agent_a_all_FILE_
#include "usage_bridgekeepers.hpp"
#include "usage_nightrun.hpp"
#include "usage_rumormill.hpp"
#include "usage_wayshrines.hpp"
namespace mjz::graph_ns::test_ns {

inline int run_agent_a() noexcept {
  int failed{};
  failed += run_rumormill();
  failed += run_bridgekeepers();
  failed += run_wayshrines();
  failed += run_nightrun();
  std::cout << "agent_a: 4 projects (rumormill, bridgekeepers, wayshrines, "
               "nightrun), "
            << failed << " total failures\n";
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
inline int run_test_graph_users_tui_comp_agent_a_agent_a_all(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_agent_a();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUICOMP_agent_a_all_FILE_
