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
#ifndef MJZ_SRC_TUI_COMP_agent_b_common_FILE_
#define MJZ_SRC_TUI_COMP_agent_b_common_FILE_
#include "../../../../base.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
namespace mjz::graph_ns::test_ns {
inline constexpr uintlen_t agent_b_width_v = 80;
inline constexpr uintlen_t agent_b_height_v = 24;
inline constexpr uint64_t agent_b_seed_v = 0x9e3779b97f4a7c15ull;
inline uint64_t agent_b_lcg(uint64_t &state) noexcept {
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
}
inline void agent_b_lcg_seed(uint64_t &state) noexcept {
  state = agent_b_seed_v;
}
inline std::size_t agent_b_visible_len(const std::string &line) noexcept {
  std::size_t cols = 0;
  for (char c : line)
    if (c != 0x1b)
      ++cols;
  return cols;
}
inline void agent_b_pad_line(std::string &out, const std::string &line) {
  std::size_t cols = 0;
  for (char c : line) {
    if (cols == agent_b_width_v)
      break;
    if (c != 0x1b) {
      out.push_back(c);
      ++cols;
    }
  }
  out.append(agent_b_width_v - cols, ' ');
  out.push_back('\n');
}
inline void agent_b_render(std::string &out,
                           const std::vector<std::string> &lines) {
  out.clear();
  std::size_t i = 0;
  for (; i < lines.size() && i < agent_b_height_v; ++i)
    agent_b_pad_line(out, lines[i]);
  for (; i < agent_b_height_v; ++i)
    agent_b_pad_line(out, std::string{});
}
inline bool agent_b_csi_clean(const std::string &frame) noexcept {
  std::size_t line_count = 0;
  for (char c : frame)
    if (c == '\n')
      ++line_count;
  if (line_count != agent_b_height_v)
    return false;
  std::size_t pos = 0;
  while (pos < frame.size()) {
    std::size_t eol = frame.find('\n', pos);
    std::size_t cols = 0;
    for (std::size_t i = pos; i < eol; ++i) {
      char c = frame[i];
      if (c == 0x1b) {
        if (i + 1 >= eol || frame[i + 1] != '[')
          return false;
        std::size_t j = i + 2;
        while (j < eol && !((frame[j] >= 0x40 && frame[j] <= 0x7e)))
          ++j;
        if (j >= eol)
          return false;
        i = j;
        continue;
      }
      ++cols;
    }
    if (cols != agent_b_width_v)
      return false;
    pos = eol + 1;
  }
  return true;
}
struct agent_b_factlog_t {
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
inline void agent_b_fuzz_report(const char *proj, uintlen_t checks,
                                uintlen_t fails) {
  std::printf("%s self-fuzz: %llu checks, %llu fails\n", proj,
              (unsigned long long)checks, (unsigned long long)fails);
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_COMP_agent_b_common_FILE_
