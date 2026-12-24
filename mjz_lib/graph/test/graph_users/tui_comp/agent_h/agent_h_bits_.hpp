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
#ifndef MJZ_TUI_COMP_agent_h_bits_FILE_
#define MJZ_TUI_COMP_agent_h_bits_FILE_
#include "../../../../opt/base.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace mjz::graph_ns::test_ns {

inline void agent_h_pad80_(std::string &line) noexcept {
  if (line.size() >= 80)
    line.resize(80);
  else
    line.append(80 - line.size(), ' ');
}

inline void agent_h_emit_(std::string &out,
                          const std::array<std::string, 24> &lines) noexcept {
  out.clear();
  for (const auto &raw : lines) {
    std::string line = raw;
    agent_h_pad80_(line);
    out += line;
    out += '\n';
  }
}

struct agent_h_lcg_t_ {
  std::uint64_t s{0x9e3779b97f4a7c15ull};
  std::uint64_t next() noexcept {
    s += 0x9e3779b97f4a7c15ull;
    std::uint64_t z = s;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
  }
  std::uint64_t below(std::uint64_t n) noexcept { return n ? next() % n : 0; }
};

inline void agent_h_fact_(const char *proj, bool ok, const char *desc,
                          uintlen_t &pass, uintlen_t &fail) noexcept {
  std::printf("%s: %s ... %s\n", proj, desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline void agent_h_fuzz_(const char *proj, std::uint64_t checks,
                          std::uint64_t fails) noexcept {
  std::printf("%s: self-fuzz: %llu checks, %llu fails\n", proj,
              (unsigned long long)checks, (unsigned long long)fails);
}

inline std::string agent_h_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
  return std::string(buf);
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_COMP_agent_h_bits_FILE_
