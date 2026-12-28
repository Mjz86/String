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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.*/
// agent_b_live_common.hpp -- THE ABSURD ARITHMETIC BAZAAR 's round-TWO shared
// rig : the 24 x 80 pane ( the clear-screen prefix + the CSI-clean body ) ,
// the fact log , the LCG , the digest extractor , the frame audit . every
// round-two game rides this + the tui_host 's three faces .
#ifndef MJZ_SRC_TUI_LIVE_agent_b_common_FILE_
#define MJZ_SRC_TUI_LIVE_agent_b_common_FILE_
#include "../../../../base.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
inline constexpr uintlen_t lv_width_v = 80;
inline constexpr uintlen_t lv_height_v = 24;
inline constexpr uintlen_t lv_frames_v = 12;
inline constexpr uintlen_t lv_prefix_v = 7; // "\x1b[2J\x1b[H"
inline constexpr uintlen_t lv_frame_bytes_v = lv_prefix_v + 24 * 81;

inline uint64_t lv_lcg(uint64_t &state) noexcept {
  state = state * 6364136223846793005ull + 1442695040888963407ull;
  return state >> 33;
}

struct lv_factlog_t {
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

// one 80-column line ( printables only , padded to the width )
inline void lv_pad(std::string &out, const std::string &line) noexcept {
  uintlen_t cols{};
  for (char c : line) {
    if (cols == lv_width_v)
      break;
    if (uint8_t(c) >= 0x20u && uint8_t(c) < 0x7fu) {
      out.push_back(c);
      ++cols;
    }
  }
  out.append(size_t(lv_width_v - cols), ' ');
  out.push_back('\n');
}

// the whole frame : the clear-screen prefix + the lines + blank fill
inline void lv_render(std::string &out,
                      const std::vector<std::string> &lines) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  size_t i = 0;
  for (; i < lines.size() && i < lv_height_v; ++i)
    lv_pad(out, lines[i]);
  for (; i < lv_height_v; ++i)
    lv_pad(out, std::string{});
}

inline bool lv_frame_ok(const std::string &frame) {
  if (frame.size() != lv_frame_bytes_v)
    return false;
  if (frame.compare(0, lv_prefix_v, "\x1b[2J\x1b[H") != 0)
    return false;
  for (uintlen_t pos = lv_prefix_v; pos < frame.size(); ++pos) {
    const uint8_t b = uint8_t(frame[pos]);
    if (b == 0x1bu)
      return false; // a stray CSI inside the body
    if (b < 0x20u && b != uint8_t('\n'))
      return false; // a control byte inside the body
  }
  for (uintlen_t row = 0; row < lv_height_v; ++row)
    if (frame[lv_prefix_v + row * 81 + 80] != '\n')
      return false;
  return true;
}

// a whole frame stream : every frame whole + the count pinned
inline bool lv_frames_ok(const std::string &frames, uintlen_t expect_count,
                         const char *&why) {
  why = "";
  if (frames.size() % lv_frame_bytes_v != 0) {
    why = "the stream is not a whole number of frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / lv_frame_bytes_v);
  if (count != expect_count) {
    why = "the frame count mismatches";
    return false;
  }
  for (uintlen_t f = 0; f < count; ++f) {
    const std::string one =
        frames.substr(size_t(f) * lv_frame_bytes_v, lv_frame_bytes_v);
    if (!lv_frame_ok(one)) {
      why = "a frame fails the 24x80 CSI-clean audit";
      return false;
    }
  }
  return true;
}

inline std::string lv_num(uintlen_t x) {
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

// the last frame 's [D] digest line ( the app prints one per frame )
inline std::string lv_digest_of(const std::string &frames) {
  if (frames.size() < lv_frame_bytes_v)
    return "";
  const std::string last =
      frames.substr(frames.size() - lv_frame_bytes_v, lv_frame_bytes_v);
  const uintlen_t hit = uintlen_t(last.find("[D] "));
  if (hit == uintlen_t(std::string::npos))
    return "";
  const uintlen_t end = uintlen_t(last.find('\n', hit));
  std::string out = last.substr(size_t(hit), size_t(end - hit));
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline std::string lv_center(const std::string &s, uintlen_t width) {
  std::string r = s.substr(0, size_t(width));
  const uintlen_t pad =
      width > uintlen_t(r.size()) ? width - uintlen_t(r.size()) : 0;
  r.insert(size_t(0), size_t(pad / 2), ' ');
  while (r.size() < size_t(width))
    r.push_back(' ');
  return r;
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_TUI_LIVE_agent_b_common_FILE_
