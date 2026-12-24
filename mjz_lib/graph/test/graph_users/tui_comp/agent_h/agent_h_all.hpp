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
#ifndef MJZ_TUI_COMP_agent_h_all_FILE_
#define MJZ_TUI_COMP_agent_h_all_FILE_
#include "usage_ferryloop.hpp"
#include "usage_mazerush.hpp"
#include "usage_openoutcry.hpp"
#include "usage_skyvalet.hpp"

namespace mjz::graph_ns::test_ns {

inline int run_agent_h() noexcept {
  int bad = 0;
  bad += run_skyvalet();
  bad += run_openoutcry();
  bad += run_mazerush();
  bad += run_ferryloop();
  return bad;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_COMP_agent_h_all_FILE_
