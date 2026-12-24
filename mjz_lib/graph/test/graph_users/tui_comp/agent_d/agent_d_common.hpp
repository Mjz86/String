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
#ifndef MJZ_SRC_TUI_AGENT_D_COMMON_FILE_
#define MJZ_SRC_TUI_AGENT_D_COMMON_FILE_
#include "../../../../../uintN.hpp"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
//
namespace mjz::graph_ns::test_ns {

inline constexpr uintlen_t ad_frame_cols_v = 80;
inline constexpr uintlen_t ad_frame_rows_v = 24;

/* the pinned-fact ledger : every fact prints "<proj>: <description> ... PASS"
   and the run ends "<proj>: N facts, 0 failed" (one line per gate). */
struct ad_facts_t {
  const char *proj{};
  uintlen_t passed{};
  uintlen_t failed{};
  void check(const char *description, bool ok) noexcept {
    ++(ok ? passed : failed);
    std::printf("%s: %s ... %s\n", proj, description, ok ? "PASS" : "FAIL");
  }
  void check_val(const char *description, uintlen_t got, uintlen_t want) {
    std::printf("%s: %s (got %llu, want %llu) ... %s\n", proj, description,
                (unsigned long long)got, (unsigned long long)want,
                got == want ? "PASS" : "FAIL");
    ++(got == want ? passed : failed);
  }
  uintlen_t finish() const {
    std::printf("%s: %llu facts, %llu failed\n", proj,
                (unsigned long long)(passed + failed),
                (unsigned long long)failed);
    return failed;
  }
};

/* the self-fuzz harness state (its own ledger, the bonus 128-bit LCG) */
struct ad_fuzz_t {
  uintlen_t checks{};
  uintlen_t fails{};
  void note(bool ok) noexcept {
    ++checks;
    if (!ok)
      ++fails;
  }
  void finish(const char *proj) const {
    std::printf("%s self-fuzz: %llu checks, %llu fails\n", proj,
                (unsigned long long)checks, (unsigned long long)fails);
  }
};

/* the deterministic fuzz engine : a 64-bit-output LCG over the house
   128-bit fixed-width uint ( the uintN big-number counter part ) . seed
   0x9e3779b97f4a7c15 , the golden-ratio constant the round pinned . */
struct ad_rng_t {
  mjz::uintN_t<version_t{}, 128> state{uint64_t(0x9e3779b97f4a7c15ull),
                                       uint64_t(0xe18a7b9d3f6c2a51ull)};
  uint64_t next() noexcept {
    state *= 0x2360ed051fc65da5ull;
    state += mjz::uintN_t<version_t{}, 128>{uint64_t(0x9e3779b97f4a7c15ull),
                                            uint64_t(0x58b6d1e2c4f70869ull)};
    uint64_t x = state.nth_word(0) ^ state.nth_word(1);
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdull;
    x ^= x >> 33;
    return x;
  }
  uintlen_t pick(uintlen_t bound) noexcept {
    return uintlen_t(next() % uint64_t(bound ? bound : 1));
  }
};

/* the frame helpers : exactly 24 rows of exactly 80 visible columns, CSI
   clean, pure in the frame index ( recomputed state, no clock, no rand ) */
inline void ad_row(std::string &out, const std::string &text) {
  std::string line = text.substr(0, ad_frame_cols_v);
  line.resize(ad_frame_cols_v, ' ');
  out += line;
  out += '\n';
}

inline void ad_bar(std::string &out, const char *label, uintlen_t value,
                   uintlen_t max_value, char fill = '#') {
  std::string line = "  ";
  line += label;
  while (line.size() < 22)
    line += ' ';
  const uintlen_t span = 56;
  uintlen_t filled =
      max_value ? uintlen_t((uint64_t(value) * span) / max_value) : 0;
  if (value && !filled)
    filled = 1;
  for (uintlen_t i = 0; i < span; i++)
    line += char(i < filled ? fill : '.');
  ad_row(out, line);
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_AGENT_D_COMMON_FILE_
