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
SOFTWARE.*/
// agent_b_wonder_common.hpp -- THE ABSURD ARITHMETIC BAZAAR 's shared frame
// rig : the 24 x 80 pane , the fact log , the LCG , the fuzz book .
#ifndef MJZ_SRC_TUI_WONDER_agent_b_common_FILE_
#define MJZ_SRC_TUI_WONDER_agent_b_common_FILE_
#include "../../../../base.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
inline constexpr uintlen_t wb_width_v = 80;
inline constexpr uintlen_t wb_height_v = 24;
inline constexpr uintlen_t wb_frames_v = 12;
inline uint64_t wb_lcg(uint64_t &state) noexcept {
  state = state * 6364136223846793005ull + 1442695040888963407ull;
  return state >> 33;
}
struct wb_factlog_t {
  const char *proj{};
  uintlen_t total{};
  uintlen_t failed{};
  void fact(const std::string &desc, bool ok) {
    ++total;
    if (!ok)
      ++failed;
    std::printf("%s: %s ... %s\n", proj, desc.c_str(), ok ? "PASS" : "FAIL");
  }
  bool finish() {
    std::printf("%s: %llu facts, %llu failed\n", proj,
                (unsigned long long)total, (unsigned long long)failed);
    return failed == 0;
  }
};
inline void wb_pad(std::string &out, const std::string &line) {
  uintlen_t cols{};
  for (char c : line) {
    if (cols == wb_width_v)
      break;
    if (uint8_t(c) < 0x80) {
      out.push_back(c);
      ++cols;
    }
  }
  out.append(size_t(wb_width_v - cols), ' ');
  out.push_back('\n');
}
inline void wb_render(std::string &out,
                      const std::vector<std::string> &lines) {
  out.clear();
  size_t i = 0;
  for (; i < lines.size() && i < wb_height_v; ++i)
    wb_pad(out, lines[i]);
  for (; i < wb_height_v; ++i)
    wb_pad(out, std::string{});
}
inline bool wb_frame_ok(const std::string &frame) {
  uintlen_t rows{};
  uintlen_t pos{};
  while (pos < frame.size()) {
    const size_t eol = frame.find('\n', pos);
    if (eol == std::string::npos)
      return false;
    uintlen_t cols{};
    for (size_t i = pos; i < eol; ++i)
      if (uint8_t(frame[i]) < 0x80 && frame[i] != '\t')
        ++cols;
    if (cols != wb_width_v)
      return false;
    pos = eol + 1;
    ++rows;
  }
  return rows == wb_height_v;
}
inline std::string wb_center(const std::string &s, uintlen_t width) {
  std::string r = s.substr(0, size_t(width));
  while (r.size() < width)
    r.push_back(' ');
  return r;
}
inline std::string wb_num(uintlen_t x) {
  std::string s{};
  if (!x)
    return "0";
  while (x) {
    s.push_back(char('0' + int(x % 10)));
    x /= 10;
  }
  std::reverse(s.begin(), s.end());
  return s;
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_WONDER_agent_b_common_FILE_
