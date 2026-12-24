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
#ifndef MJZ_TUICOMP_agent_a_common_FILE_
#define MJZ_TUICOMP_agent_a_common_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../tuple.hpp"
#include "../../../../csr.hpp"
namespace mjz::graph_ns::test_ns {

inline constexpr uintlen_t tui_rows_v = 24;
inline constexpr uintlen_t tui_cols_v = 80;

inline std::string bstr_view_to_std_string(
    const mjz::bstr_ns::base_string_view_t<version_t{}> &view) noexcept {
  return std::string(view.ptr, view.ptr + view.len);
}

template <class FmtT>
inline std::string mjz_format_line(const FmtT &fmt, auto &&...args) noexcept {
  auto &&str = mjz::bstr_ns::format_ns::format(
      fmt, std::forward<decltype(args)>(args)...);
  return bstr_view_to_std_string(
      str.to_base_view_pv_fn_(mjz::unsafe_ns::unsafe_v));
}

struct fact_log_t {
  const char *game{};
  int failed{};
  int total{};
  void note(bool ok, const char *what) noexcept {
    std::cout << game << ": " << what << " ... " << (ok ? "PASS" : "FAIL")
              << "\n";
    ++total;
    failed += !ok;
  }
  template <class T, class U>
  void eq(const char *what, const T &got, const U &want) noexcept {
    bool ok = (got == want);
    std::cout << game << ": " << what << " (computed ";
    if constexpr (requires { std::cout << +got; })
      std::cout << +got;
    else
      std::cout << got;
    std::cout << ") ... " << (ok ? "PASS" : "FAIL") << "\n";
    ++total;
    failed += !ok;
  }
  template <class T, class U>
  void le(const char *what, const T &got, const U &want) noexcept {
    bool ok = (got <= want);
    std::cout << game << ": " << what << " (computed " << +got << ", limit "
              << +want << ") ... " << (ok ? "PASS" : "FAIL") << "\n";
    ++total;
    failed += !ok;
  }
};

struct lcg_t {
  uint64_t state{0x9e3779b97f4a7c15};
  uint64_t next() noexcept {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
  }
  uint64_t below(uint64_t bound) noexcept { return next() % bound; }
};

struct cell_t {
  uintlen_t r{};
  uintlen_t c{};
};

struct screen_t {
  std::array<std::string, tui_rows_v> rows{};

  screen_t() noexcept {
    for (auto &row : rows)
      row.assign(tui_cols_v, ' ');
  }
  static bool is_route_char(char ch) noexcept {
    return ch == '-' || ch == '|' || ch == '+';
  }
  static bool is_locked_char(char ch) noexcept {
    return bool(std::isalnum(uint8_t(ch))) || ch == '<' || ch == '>' ||
           ch == '^' || ch == 'v' || ch == 'X' || ch == '(' || ch == ')';
  }
  void stamp(uintlen_t r, uintlen_t c, char ch) noexcept {
    if (tui_rows_v <= r || tui_cols_v <= c)
      return;
    rows[r][c] = ch;
  }
  void stamp_text(uintlen_t r, uintlen_t c, const std::string &txt) noexcept {
    for (uintlen_t i{}; i < txt.size(); ++i)
      stamp(r, c + i, txt[i]);
  }
  void stamp_center(uintlen_t r, const std::string &txt) noexcept {
    if (tui_cols_v <= txt.size())
      return;
    stamp_text(r, (tui_cols_v - uintlen_t(txt.size())) / 2, txt);
  }
  void route_cell(uintlen_t r, uintlen_t c, char ch) noexcept {
    if (tui_rows_v <= r || tui_cols_v <= c)
      return;
    char &cur = rows[r][c];
    if (is_locked_char(cur))
      return;
    if (cur == ' ') {
      cur = ch;
      return;
    }
    cur = (cur == ch) ? ch : '+';
  }
  void node_label(uintlen_t r, uintlen_t c, const std::string &label) noexcept {
    stamp_text(r, c, label);
  }
  std::vector<cell_t> draw_route(std::initializer_list<cell_t> corners,
                                 char end_ch) noexcept {
    std::vector<cell_t> pts{corners};
    std::vector<cell_t> cells{};
    if (pts.size() < 2)
      return cells;
    for (uintlen_t s{}; s + 1 < pts.size(); ++s) {
      const cell_t &a = pts[s];
      const cell_t &b = pts[s + 1];
      if (a.r != b.r && a.c != b.c)
        return cells;
      bool horizontal = (a.r == b.r);
      char fill = horizontal ? '-' : '|';
      cell_t lo = a, hi = b;
      if (horizontal && b.c < a.c)
        std::swap(lo, hi);
      if (!horizontal && b.r < a.r)
        std::swap(lo, hi);
      uintlen_t span = horizontal ? (hi.c - lo.c) : (hi.r - lo.r);
      for (uintlen_t i{}; i <= span; ++i) {
        cell_t at = horizontal ? cell_t{lo.r, uintlen_t(lo.c + i)}
                               : cell_t{uintlen_t(lo.r + i), lo.c};
        bool first_cell = (s == 0 && i == 0);
        bool last_cell = (s + 2 == pts.size() && i == span && 0 < span);
        bool corner_cell = (i == span && s + 2 < pts.size());
        if (first_cell)
          route_cell(at.r, at.c, fill);
        else if (last_cell)
          route_cell(at.r, at.c, end_ch);
        else if (corner_cell)
          route_cell(at.r, at.c, '+');
        else
          route_cell(at.r, at.c, fill);
        cells.push_back(at);
      }
    }
    return cells;
  }
  void render(std::string &out) const noexcept {
    out.clear();
    out.reserve(tui_rows_v * (tui_cols_v + 1));
    for (const auto &row : rows) {
      out.append(row);
      out.push_back('\n');
    }
  }
};

inline void frame_border(screen_t &scr, const std::string &title,
                         const std::string &subtitle) noexcept {
  std::string bar{};
  bar.assign(tui_cols_v, '=');
  scr.stamp_text(0, 0, bar);
  scr.stamp_text(tui_rows_v - 1, 0, bar);
  scr.stamp_center(1, title);
  scr.stamp_center(2, subtitle);
}

inline void frame_status(screen_t &scr, uintlen_t row,
                         const std::string &txt) noexcept {
  scr.stamp_text(row, 1, txt.substr(0, tui_cols_v - 2));
}

inline std::string dec_of(uintlen_t v) noexcept {
  std::string out{};
  do {
    out.push_back(char('0' + v % 10));
    v /= 10;
  } while (v);
  std::ranges::reverse(out);
  return out;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUICOMP_agent_a_common_FILE_
