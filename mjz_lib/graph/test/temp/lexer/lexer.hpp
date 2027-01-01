
#ifndef MJZ_MCC_SRC_LEXER_lexer_FILE_
#define MJZ_MCC_SRC_LEXER_lexer_FILE_
#include "../parser/base.hpp"

namespace mcc::lexer_ns {

constexpr static inline auto is_samily_fnfn = [](operator_family_e f) noexcept {
  return [f](const unprocessed_token_t &tkn) noexcept -> bool {
    if (+f)
      return +(tkn.family & f) != 0;
    return +tkn.family == 0;
  };
};

constexpr static inline auto is_escaped_fn =
    is_samily_fnfn(operator_family_e::escaped);
constexpr static inline auto is_keyword_fn =
    is_samily_fnfn(operator_family_e::keyword);

constexpr static inline auto is_identifier_fn =
    is_samily_fnfn(operator_family_e::identifier);
constexpr static inline auto is_literal_fn =
    is_samily_fnfn(operator_family_e::literal);

MJZ_CX_FN std::vector<line_t> file_to_lines(const file_t &file) noexcept {
  uintlen_t line_i{};
  std::vector<line_t> ret{};
  ret.reserve(size_t(std::ranges::count_if(file.content, is_newline_char_fn)));
  auto view_ = std::span(file.content);
  uintlen_t prev_i{};
  for (const char &line_text : view_ | std::views::filter(is_newline_char_fn)) {
    line_t line_section{};
    // index 0 is reserved for null lines( the line not being present but AST
    // existing),
    line_section.index = ++line_i;
    line_section.count = 1;
    line_section.content.i = uintlen_t((&line_text) - view_.data());
    line_section.content.n = line_section.content.i - prev_i;
    prev_i = line_section.content.i + 1;
    ret.push_back(line_section);
  }

  if (prev_i < view_.size()) {
    line_t line_section{};
    line_section.index = ++line_i;
    line_section.content.i = prev_i;
    line_section.count = 1;
    line_section.content.n = view_.size() - prev_i;
    ret.push_back(line_section);
  }
  return ret;
}
MJZ_CX_FN std::span<const line_t>
lines_for_range_fn(index_range_t ir_,
                   std::span<const line_t> lines_span) noexcept {
  return std::ranges::equal_range(
      lines_span, ir_,
      [](const auto &lhs, const auto &rhs) noexcept -> bool {
        return index_range_t::partial_compare_range(lhs, rhs, true) < 0;
      },
      [](line_t l) noexcept { return l.content; });
}

MJZ_CX_FN str_t lexer_top_error_massage_in(
    const merr_t &error, std::span<const line_t> lines_span,
    uintlen_t max_line_view_behind = 2,
    uintlen_t max_line_view_infront = 1) noexcept {
  if (!lines_span.size())
    return format("{}  :\n openning failed with error :\n {}\n"_fmt,
                  error.loc.file.path, error.err);

  uintlen_t start_index =
      std::min<uintlen_t>(lines_span.size(), error.loc.line_index - 1);
  uintlen_t end_index = std::min<uintlen_t>(
      lines_span.size(),
      start_index +
          std::min<uintlen_t>(lines_span.size(), error.loc.line_count));
  uintlen_t lines_count = end_index - start_index;

  if (!lines_count) {
    return format("{}:\n {}\n"_fmt, error.loc.file.path, error.err);
  }
  auto err_lines_span = lines_span.subspan(start_index, lines_count);
  auto min_err_lines_span =
      lines_for_range_fn(error.loc.smallsec, err_lines_span);

  uintlen_t offset =
      uintlen_t(min_err_lines_span.data() - err_lines_span.data());
  uintlen_t end_offset = uintlen_t(min_err_lines_span.size()) + offset;
  offset = std::max(max_line_view_behind, offset) - max_line_view_behind;
  end_offset =
      std::min(end_offset + max_line_view_infront, err_lines_span.size());
  min_err_lines_span = err_lines_span.subspan(offset, end_offset - offset);
  auto line_highlight = [&](uintlen_t i_in) noexcept {
    if (error.loc.smallsec.has_inside(i_in))
      return '^';
    if (error.loc.section.has_inside(i_in))
      return '-';
    return ' ';
  };

  auto line_err_content = [&](line_t l) noexcept {
    return format(
        "\n{}\n{:s}"_fmt,
        error.loc.file.content.make_substring(l.content.i, l.content.n),
        l.content.iota() | std::views::transform(line_highlight));
  };
  return format("{}:{}  :{:s} {}\n"_fmt, error.loc.file.path, start_index + 1,
                min_err_lines_span | std::views::transform(line_err_content),
                error.err);
}

MJZ_CX_FN str_t
lexer_error_massage_in(std::span<const merr_t> error,
                       std::span<const line_t> lines_span) noexcept {
  return format(
      "{:s}"_fmt,
      error | std::views::transform([lines_span](const merr_t &err) noexcept {
        return lexer_top_error_massage_in(err, lines_span);
      }));
}
struct lexer_t : lexer_output_base_t {
  uintN_t<version_v, 1024 + 64> big_uint_;
  std::array<char, 1024> text_buffer;
  std::array<std::vector<uintlen_t>, open_range_v.size() + 1> index_open_back{};
  MJZ_CX_LEX_FN lexer_t(const file_t &file_) noexcept
      : file{file_}, file_view{file.content.make_subview(unsafe_ns::unsafe_v)} {
  }
  const file_t &file;
  view_t file_view{};
  str_t lit_buf{};
  uintlen_t text_begin_out{};
  uintlen_t text_end_out{};
  uintlen_t text_begin{};
  uintlen_t text_end{};
  uintlen_t line_begin{};
  uintlen_t line_end{};
  uintlen_t next_line_pos{};
  uintlen_t last_incomplete_group_begin{};
  uintlen_t last_incomplete_group_end{};

  bool allow_huge{};
  bool is_escaped{};
  bool was_space{};
  bool was_line{};

  MJZ_CX_ND_FN auto set_text_range_to(uintlen_t begin_i, uintlen_t end_i,
                                      bool realse) noexcept {
    uintlen_t t_text_begin = text_begin;
    uintlen_t t_text_end = text_end;
    text_begin = begin_i;
    text_end = end_i;
    return releaser_t{[t_text_begin, t_text_end, realse, this]() noexcept {
      if (!realse)
        return;
      text_begin = t_text_begin;
      text_end = t_text_end;
    }};
  }
  MJZ_CX_ND_FN auto set_line_bounds_to(line_t line,
                                       bool realse = true) noexcept {
    return releaser_t{
        [t_line_begin = std::exchange(line_begin, +line.index),
         t_line_end = std::exchange(line_end, line.count + line.index),
         t_text_begin = std::exchange(text_begin, +line.content.i),
         t_text_end = std::exchange(text_end, line.content.i + line.content.n),
         realse, this]() noexcept {
          if (!realse)
            return;
          line_begin = t_line_begin;
          line_end = t_line_end;
          text_begin = t_text_begin;
          text_end = t_text_end;
        }};
  }
  MJZ_CX_ND_FN auto set_text_bounds_to(expr_t expr,
                                       bool realse = true) noexcept {
    return set_text_range_to(expr.line.content.i,
                             expr.line.content.i + expr.line.content.n, realse);
  }

  MJZ_CX_LEX_FN void clear_pass1() noexcept {
    next_push(expr_t::eof_kind);
    if (last_incomplete_group_begin != last_incomplete_group_end) {
      MJZ_UNUSED auto bounds_ = set_text_range_to(
          last_incomplete_group_begin, last_incomplete_group_end, true);
      error("incomplete literal at end of file"_view);
    }
  }
  // MJZ_CX_FN
  MJZ_CX_NL_FN void error(sview_t msg) noexcept { return error(str_t(msg)); }
  MJZ_CX_FN void error(str_t msg) noexcept {
    text_end_out = std::max(text_end_out, text_end);
    return error(merr_t{
        .err{std::move(msg)},
        .loc{.section{.i = text_begin_out, .n = text_end_out - text_begin_out},
             .smallsec{.i = text_begin, .n = text_end - text_begin},
             .line_index = line_begin,
             .line_count = 1 + line_end - line_begin,
             .file = file}});
  }
  MJZ_CX_FN void error(merr_t &&err) noexcept {
    errors.push_back(std::move(err));
  }
  MJZ_CX_LEX_FN uintlen_t leftsz(uintlen_t i = 0) const noexcept {
    uintlen_t sz = file_view.size();
    return sz - std::min(sz, text_end + i);
  }
  MJZ_CX_LEX_FN view_t aheads(uintlen_t i = 0,
                              uintlen_t count = uintlen_t(-1)) const noexcept {
    uintlen_t sz = file_view.size();
    count = std::min(sz, count);
    i += text_end;
    return file_view(i, i + count);
  }
  MJZ_CX_LEX_FN std::optional<char> ahead(uintlen_t i = 0) const noexcept {
    return file_view[text_end + i];
  }
  MJZ_CX_LEX_FN bool matches(view_t view, uintlen_t i = 0) const noexcept {
    return file_view(text_end + i).starts_with(view);
  }
  MJZ_CX_LEX_FN std::optional<uintlen_t> finds(view_t view,
                                               uintlen_t bounds = uintlen_t(-1),
                                               uintlen_t i = 0) const noexcept {

    uintlen_t sz = file_view.size();
    bounds = std::min(sz, bounds);
    bounds = std::max(bounds + text_end + i, bounds);
    auto v = file_view.make_subview(0, bounds);
    i = v.find(view, text_end + i);
    if (v.size() < i)
      return {};
    return i - text_end;
  }
  MJZ_CX_LEX_FN uintlen_t will_finds(view_t view,
                                     uintlen_t bounds = uintlen_t(-1),
                                     uintlen_t i = 0) const noexcept {
    uintlen_t sz = file_view.size();
    bounds = std::min(sz, bounds);
    bounds = std::max(bounds + text_end + i, bounds);
    auto v = file_view.make_subview(0, bounds);
    i = v.find(view, text_end + i);
    if (v.size() < i)
      i = bounds;
    return i - text_end;
  }

  MJZ_CX_LEX_FN void register_first_line() noexcept {
    std::span<const char> view = std::span<const char>{file_view};
    line_t line{};
    line.content.i = 0;
    line.content.n = next_line_pos = uintlen_t(
        std::ranges::find_if(view, is_newline_char_fn) - view.begin());
    line.count = line_end = line_begin = line.index = 1;
    if constexpr (mjz_do_prefetch_v)
      mjz_prefetch_p(file_view.data() + next_line_pos);
    line_groups.push_back(line);
  }
  MJZ_CX_FN void register_next_line() noexcept {

    std::span<const char> view = std::span<const char>{file_view};
    if (next_line_pos == view.size())
      return;
    next_line_pos++;
    auto pos =
        uintlen_t(std::ranges::find_if(view.begin() + intlen_t(next_line_pos),
                                       view.end(), is_newline_char_fn) -
                  view.begin());
    line_t line{};
    line.content.i = next_line_pos;
    line.content.n = pos - next_line_pos;
    line.index = ++line_end;
    line.count = 1;
    next_line_pos = pos;
    if constexpr (mjz_do_prefetch_v)
      mjz_prefetch_p(file_view.data() + next_line_pos);
    line_groups.push_back(line);
  }
  MJZ_CX_LEX_FN void register_lines() noexcept {
    while (next_line_pos < text_end)
      register_next_line();
  }

  MJZ_CX_LEX_FN bool next(expr_t::kind_e kind) noexcept {
    if (text_begin == text_end) {
      return false;
    }
    return next_push(kind);
  }
  MJZ_CX_FN bool next_push(expr_t::kind_e kind) noexcept {

    expr_t litteral_expr{};
    litteral_expr.expr_kind = kind;
    litteral_expr.line.content.i = text_begin;
    litteral_expr.line.content.n = text_end - text_begin;
    litteral_expr.line.index = line_begin;
    litteral_expr.line.count = line_end - line_begin + 1;
    text_end_out = std::max(text_end_out, text_end);
    push_expr(litteral_expr);
    line_begin = line_end;
    text_begin = text_end;
    text_end_out = std::max(text_end_out, text_end);
    return true;
  }
  MJZ_CX_LEX_FN bool litte_space() noexcept {
    while (is_opt_fnfn(is_little_space_fn)(ahead()))
      text_end++;
    return next(expr_t::space_kind);
  }
  MJZ_CX_LEX_FN bool line_space() noexcept {
    while (is_opt_fnfn(is_newline_char_fn)(ahead())) {
      text_end++;
    }
    register_lines();
    return next(expr_t::newline_kind);
  }

  MJZ_CX_LEX_FN bool space() noexcept {
    bool had_space = false;
    while (line_space() || litte_space())
      had_space = true;
    return had_space;
  }

  MJZ_CX_LEX_FN bool skip() noexcept {
    if (!ahead())
      return false;
    text_end++;
    register_lines();

    return next(expr_t::idk_kind) &&
           (error(" this was skiped by error  "_view), true);
  }
  // has the last check before exit of loop
  MJZ_CX_LEX_FN bool invalid() noexcept {
    while (isnt_opt_fnfn(is_valid_char_fn)(ahead())) {
      text_end++;
    };
    register_lines();
    return next(expr_t::idk_kind) &&
           (error(
                "invalid byte was used here outside of a literal or a comment ! , probably a '`' "_view),
            true);
  }

  MJZ_CX_LEX_FN bool pure_mathy_is_ahead() noexcept {
    return is_opt_fnfn(is_mathy_char_fn)(ahead()) &&
           !(matches("//"_view) || matches("/*"_view) || matches("*/"_view) ||
             matches("/#"_view) || matches("#/"_view));
  }
  MJZ_CX_LEX_FN bool mathy() noexcept {
    while (pure_mathy_is_ahead())
      text_end++;
    return next(expr_t::mathy_kind);
  }
  MJZ_CX_LEX_FN bool namy() noexcept {
    if (!is_opt_fnfn(is_non_numeric_char_fn)(ahead())) {
      return false;
    }
    while (is_opt_fnfn(is_valid_not_mathy)(ahead()))
      text_end++;
    return next(expr_t::namey_kind);
  }

  MJZ_CX_LEX_FN bool single_comment() noexcept {
    if (!matches("//"_view))
      return false;
    text_end = next_line_pos;
    return next(expr_t::single_comment_kind);
  }

  MJZ_CX_LEX_FN bool double_comment_open(uintlen_t &nest_comment) noexcept {
    if (!matches("/*"_view))
      return false;
    nest_comment++;
    text_end += 2;
    return true;
  }
  MJZ_CX_LEX_FN bool double_comment_close(uintlen_t &nest_comment) noexcept {
    if (!nest_comment)
      return false;
    if (!matches("*/"_view))
      return false;
    nest_comment--;
    text_end += 2;
    return true;
  }
  MJZ_CX_LEX_FN bool double_comment() noexcept {
    if (!matches("/*"_view))
      return false;
    uintlen_t nest_comment_end{text_end + 2};
    uintlen_t nest_comment{};
    while (true) {
      while (double_comment_open(nest_comment) ||
             double_comment_close(nest_comment))
        nest_comment_end = text_end;
      if (!ahead() || !nest_comment)
        break;
      text_end++;
    };

    if (nest_comment) {
      text_end = nest_comment_end;

      register_lines();
      error(format(
          " nestable comment with nesting depth {}  not closed before end of file , expected  */ after line {}   "_fmt,
          nest_comment, line_end));
    } else {
    }
    return next(expr_t::double_comment_kind);
  }
  MJZ_CX_LEX_FN view_t skip_raw(sview_t termi_aprox) noexcept {
    view_t skip{"\\n"_view};
    auto termi = finds(termi_aprox);
    if (!termi) {
      text_end = next_line_pos;
      return skip;
    }
    uintlen_t index{*termi};
    skip = termi_aprox;
    *termi += termi_aprox.size();
    while (index != 0) {
      if (is_opt_fnfn(is_newline_char_fn)(ahead(index)))
        break;
      if (ahead(index) == ')') {
        skip = aheads(index, *termi - index);
        break;
      }
      index--;
    };
    text_end += *termi;
    return skip;
  }
  MJZ_CX_LEX_FN bool raw_comment() noexcept {
    if (!matches("/#"_view))
      return false;

    text_end += 2;
    auto opt = finds("("_view, 33);
    if (!opt) {
      error(
          "raw comment literal terminator is not specified , format is /#TERMINATOR( blah blah blah )TERMINATOR#/ , TERMINATOR less than 33 bytes "_view);
      return next(expr_t::idk_kind);
    }
    uintlen_t i{*opt};
    char *it = text_buffer.data();
    char *beg = it;
    *it++ = ')';
    for (char c : aheads(0, i))
      *it++ = c;
    *it++ = '#';
    *it++ = '/';
    text_end += i;
    dview_t termi{beg, uintlen_t(it - beg)};
    opt = finds(termi);
    if (opt) {
      text_end += *opt + termi.size();
    } else {

      view_t skip = skip_raw("#/"_view);

      error(format(
          "raw comment terminator \'{}\' not found till the end of file , skipping near match of \'{}\'   "_fmt,
          termi, skip));

      register_lines();
      return next(expr_t::idk_kind);
    }
    register_lines();
    return next(expr_t::raw_comment_kind);
  }

  MJZ_CX_LEX_FN bool raw_quote() noexcept {
    if (!matches("R\""_view))
      return false;

    text_end += 2;
    auto opt = finds("("_view, 33);
    if (!opt) {
      error(
          "raw string literal terminator is not specified , format is R\"TERMINATOR( blah blah blah )TERMINATOR\" , TERMINATOR less than 33 bytes "_view);
      return next(expr_t::idk_kind);
    }
    uintlen_t i{*opt};
    char *it = text_buffer.data();
    char *beg = it;
    *it++ = ')';
    for (char c : aheads(0, i))
      *it++ = c;
    *it++ = '\"';
    text_end += i;
    dview_t termi{beg, uintlen_t(it - beg)};
    opt = finds(termi);
    if (opt) {
      text_end += *opt + termi.size();
    } else {

      view_t skip = skip_raw("\""_view);

      error(format(
          "raw string terminator \'{}\' not found till the end of file , skipping near match of \'{}\'   "_fmt,
          termi, skip));

      register_lines();
      return next(expr_t::idk_kind);
    }
    register_lines();
    return next(expr_t::raw_litteral_kind);
  }
  MJZ_CX_LEX_FN bool non_space() noexcept {
    return (raw_quote() || quote() || single_comment() || double_comment() ||
            raw_comment() || non_space_outside());
  }
  MJZ_CX_LEX_FN bool non_space_outside() noexcept {
    return mathy() || namy() || numbery();
  }

  MJZ_CX_FN void update_out() noexcept {
    text_begin_out = text_end_out = text_begin;
    if constexpr (mjz_do_prefetch_v)
      mjz_prefetch_p(file_view.data() + text_end_out);
  }
  MJZ_CX_FN void process() noexcept {
    register_first_line();
    while (space() || non_space() || invalid() || skip())
      update_out();
    clear_pass1();
    pair_up_open_close();
    if (errors.size()) {
      MJZ_UNUSED scope_switcher_t ss_{line_begin, uintlen_t()};
      error(
          format(" {} lexical errors generated in file  "_fmt, errors.size()));
    }
  }

  MJZ_CX_LEX_FN std::optional<uintlen_t>
  numbery_not_mathy_in_numeric_len(uintlen_t i = 0,
                                   bool allowed_seperators = true) noexcept {
    if (!is_opt_fnfn(is_numeric_char_fn)(ahead(i)))
      return {};
    i++;
    bool can_have{allowed_seperators};
    while (is_opt_fnfn(is_valid_not_mathy_in_numeric)(ahead(i))) {
      if (!is_opt_fnfn(is_valid_not_mathy)(ahead(i - 1))) {
        if (!can_have)
          return i;

        can_have = false;
      } else {
        can_have = allowed_seperators;
      }
      i++;
    }
    if (is_opt_fnfn(is_valid_not_mathy)(ahead(i - 1)))
      return i;
    return i - 1;
  }
  MJZ_CX_LEX_FN pair_t<uintlen_t, bool>
  match_numbery_section(auto &numeric_ch_fn) noexcept {
    uintlen_t i{};
    bool has_dot{};
    if (is_opt_fnfn(is_logical_seperator_fn)(ahead(i))) {
      has_dot = '.' == ahead(i);
      i++;
    }

    if (!is_opt_fnfn(numeric_ch_fn)(ahead(i))) {
      return {};
    }
    i++;
    return {i, has_dot};
  }
  MJZ_CX_LEX_FN bool match_numbery_generic(auto &numeric_ch_fn,
                                           expr_t::kind_e kind) noexcept {
    if (!is_opt_fnfn(numeric_ch_fn)(ahead())) {
      return next(expr_t::idk_kind) &&
             (error(
                  " prefix indicated a number but number was not specified "_view),
              true);
    }
    expr_t::kind_e first_kind{expr_t::numbry_kind};
    while (true) {
      auto [i, has_dot] = match_numbery_section(numeric_ch_fn);
      if (!i)
        break;
      if (!has_dot) {
        text_end += i;
        continue;
      }
      next(first_kind);
      allow_huge = true;
      first_kind = kind;
      text_end++;
      next(expr_t::litdot_kind);
      text_end += i - 1;
    };
    next(first_kind);
    allow_huge = false;
    return true;
  }

  MJZ_CX_LEX_FN bool match_numbery(auto &numeric_ch_fn, expr_t::kind_e kind,
                                   bool exact) noexcept {
    if (exact) {
      return match_numbery_generic(numeric_ch_fn, kind);
    } else {
      return match_numbery_generic(is_valid_not_mathy, kind);
    }
  }
  MJZ_CX_LEX_FN bool hex_numbery(bool exact) noexcept {
    if (!matches("0x"_view) && !matches("0X"_view))
      return false;
    text_end += 2;
    return match_numbery(is_hex_char_fn, expr_t::numbry_hex_kind, exact);
  }
  MJZ_CX_LEX_FN bool oct_numbery(bool exact) noexcept {
    if (!matches("0o"_view) && !matches("0O"_view))
      return false;
    text_end += 2;
    return match_numbery(is_oct_char_fn, expr_t::numbry_oct_kind, exact);
  }

  MJZ_CX_LEX_FN bool bin_numbery(bool exact) noexcept {
    if (!matches("0b"_view) && !matches("0B"_view))
      return false;
    text_end += 2;
    return match_numbery(is_bin_char_fn, expr_t::numbry_bin_kind, exact);
  }
  MJZ_CX_LEX_FN bool dec_numbery(bool exact) noexcept {
    if (!is_opt_fnfn(is_numeric_char_fn)(ahead()))
      return false;
    if (matches("0D"_view) || matches("0d"_view)) {
      text_end += 2;
    }

    return match_numbery(is_numeric_char_fn, expr_t::numbry_dec_kind, exact);
  }
  MJZ_CX_LEX_FN bool adv_numbery(bool exact) noexcept {
    return hex_numbery(exact) || bin_numbery(exact) || oct_numbery(exact) ||
           dec_numbery(exact);
  }

  MJZ_CX_LEX_FN bool numbery() noexcept {
    if (!is_escaped) {
      return adv_numbery(false);
    }
    auto opt = numbery_not_mathy_in_numeric_len();
    if (!opt)
      return false;

    text_end += *opt;
    // 9
    asserts(next(expr_t::numbry_kind));
    return true;
  }

  MJZ_CX_LEX_FN view_t as_content(expr_t expr) const noexcept {
    return file_view.make_subview(expr.line.content.i, expr.line.content.n);
  }
  MJZ_CX_LEX_FN str_t astr_content(expr_t expr) const noexcept {
    return astr_range(expr.line.content.i, expr.line.content.n);
  }
  MJZ_CX_LEX_FN str_t astr_range(uintlen_t i, uintlen_t n) const noexcept {
    return file.content.make_substring(i, n);
  }
  MJZ_CX_LEX_FN static bool is_nothing(unprocessed_token_t expr) noexcept {
    return is_nothing(expr.state);
  }
  MJZ_CX_LEX_FN static bool is_nothing(keyword_e kw) noexcept {
    return lexer_ns::is_nothing(kw);
  }

  MJZ_CX_LEX_FN bool
  is_persistant_nothing(unprocessed_token_t expr) const noexcept {
    return expr.state == keyword_e::eof_token ||
           (is_nothing(expr) && dont_earse_nothing);
  }
  MJZ_CX_LEX_FN void push_uexpr(unprocessed_token_t expr) noexcept {
    if (!is_persistant_nothing(expr)) {
      if (is_nothing(expr)) {
        return;
      }
      if (!expr.line.content.n)
        return;
    }
    expr.as_morphed(expr.state);
    MJZ_UNUSED auto bounds_ = set_text_bounds_to(expr);
    unprocessed_push(expr);
  };
  MJZ_CX_LEX_FN expr_t non_space_mathy_push(view_t view, expr_t expr) noexcept {
    do {
      auto [key, len] = starts_with_operator(view);
      if (!len)
        break;
      unprocessed_token_t before = unprocessed_token_t{expr};
      before.state = key;
      view.as_subview(len);
      before.line.content.n = len;
      expr.line.content.i += len;
      expr.line.content.n -= len;
      push_uexpr(before);

    } while (true);

    return expr;
  };
  MJZ_CX_LEX_FN void push_expr(expr_t expr) noexcept {
    unprocessed_token_t elem{expr};
    auto view = as_content(elem);
    bool is_space_{};
    bool is_line_{};
    // RAII-style
    MJZ_RAII_RELEASE {
      was_line = is_line_;
      was_space = is_space_;
    };
    switch (expr.expr_kind) {
    case expr_t::eof_kind:
      elem.state = keyword_e::eof_token;
      break;
    case expr_t::raw_comment_kind:
      elem.state = keyword_e::raw_comment_start_token;
      is_space_ = true;
      break;
    case expr_t::double_comment_kind:
      elem.state = keyword_e::comment_start_token;
      is_space_ = true;
      break;
    case expr_t::single_comment_kind:
      elem.state = keyword_e::line_comment_token;
      is_space_ = true;
      break;
    case expr_t::space_kind:
      elem.state = keyword_e::space_token;
      is_space_ = true;
      break;
    case expr_t::newline_kind:
      elem.state = keyword_e::newline_token;
      is_line_ = true;
      break;
    case expr_t::raw_litteral_kind:
      elem.state = keyword_e::raw_string_token;
      break;
    case expr_t::single_litteral_kind:

      elem.state = keyword_e::char_quote_token;
      break;
    case expr_t::double_litteral_kind:
      elem.state = keyword_e::string_quote_token;
      break;
    case expr_t::numbry_dec_kind:
      MJZ_FALLTHROUGH;
    case expr_t::numbry_bin_kind:
      MJZ_FALLTHROUGH;
    case expr_t::numbry_hex_kind:
      MJZ_FALLTHROUGH;
    case expr_t::numbry_oct_kind:
      MJZ_FALLTHROUGH;
    case expr_t::numbry_kind:
      elem.as_morphed(keyword_e::number_token);
      break;
    case expr_t::namey_kind:
      // id if no keyword
      elem.state = get_keyword(view);
      break;
    case expr_t::litdot_kind:
      MJZ_FALLTHROUGH;
    case expr_t::mathy_kind:
      expr = non_space_mathy_push(view, expr);
      if (expr.line.content.n)
        error("following operator not recognized  "_view);
      return;
    case expr_t::idk_kind:
      MJZ_FALLTHROUGH;
    default:
      expr.expr_kind = expr_t::idk_kind;
      elem.state = keyword_e::invalid_token;
      break;
    };
    return push_uexpr(elem);
  }
  MJZ_CX_LEX_FN void unprocessed_push(unprocessed_token_t tokens) noexcept {
    if (is_escaped_fn(tokens)) {
      if (tokens.state != keyword_e::backslash_token) {
        error(" implicit keywords cannot be explicitly used "_view);
      } else {
        if (is_escaped) {
          error(" escape is not valid before escape"_view);
        }
        is_escaped = true;
      }
      if (dont_earse_nothing) {
        push_this_token(token_t{.expr{tokens}});
      }
      return;
    }
    if (!is_persistant_nothing(tokens)) {
      if (is_escaped) {
        if (!(is_keyword_fn(tokens) || is_literal_fn(tokens) ||
              is_identifier_fn(tokens))) {
          error(
              " escape is only valid before keywords, identifiers and literals"_view);
        } else {
          tokens.family |= operator_family_e::escaped;
        }
        is_escaped = false;
      }
      if (is_samily_fnfn(operator_family_e::reserved)(tokens)) {
        error(" do not the the reserved operator/keyword "_view);
      }
      if (is_samily_fnfn(operator_family_e::none)(tokens)) {
        error(
            "block comment terminator without matching  (comments look like code here ) "_view);
      }
      if (is_identifier_fn(tokens) && !is_valid_utf8_fn(as_content(tokens))) {
        error(" identifier must be valid for UTF8 "_view);
      }
    }
    tokens.lexeme_alter();
    unprocessed_token_t tok = tokens;
    str_t view = astr_content(tok);
    bool is_escaped_ = is_escaped_fn(tok);
    token_t elem{.expr{tok}};
    switch (tok.state) {
    case keyword_e::number_token: {
      if (is_escaped_)
        break;
      if (auto opt =
              format_numeric_left_unresolved(view, may_pre_raidex(tok))) {
        elem.data = *std::move(opt);
        if (view.size()) {
          elem.expr.line.content.n -= view.size();
          uintlen_t sz9 = elem.expr.line.content.n;
          push_token(std::move(elem));
          was_space = false;
          was_line = false;
          elem = token_t{.expr{tok}};
          elem.expr.line.content.i += sz9;
          elem.expr.line.content.n = view.size();
          char ch_ = *view[0];
          elem.expr.as_morphed(keyword_e::identifier_token);

          elem.data = token_t::identifier{.name{astr_content(elem.expr)}};
          if (is_numeric_char_fn(ch_) || is_seperator_fn(ch_)) {
            MJZ_UNUSED auto bounds_ = set_text_bounds_to(elem.expr);
            auto v_ = as_content(tok);
            error(format(
                "  numeral got terminated unexpectedly e.g, in {} , {} is expected to be seperated from {},  but the second one starts with a '{}' "_fmt,
                v_, v_(0, v_.size() - view.size()), view, ch_));
          }
          is_escaped_ = true;
        }
      } else {
        error(std::move(opt).error().err);
      }

    } break;

    case keyword_e::char_quote_token:

      MJZ_FALLTHROUGH;
    case keyword_e::string_quote_token: {
      if (is_escaped_) {
        view = std::move(lit_buf);
        break;
      }
      elem.data = token_t::litteral{
          .content{std::move(lit_buf)},
          .what = (elem.expr.state == keyword_e::char_quote_token
                       ? token_t::litteral::what_e::single_char
                       : token_t::litteral::what_e::multi_char)};

    } break;
    case keyword_e::raw_string_token: {
      uintlen_t termi_len = view.find('(');
      view.as_substring(termi_len + 1, view.size() - termi_len * 2 - 1);
      if (is_escaped_) {
        break;
      }
      elem.data = token_t::litteral{.content{std::move(view)},
                                    .what = token_t::litteral::what_e::raw};
    } break;
    case keyword_e::identifier_token: {
      is_escaped_ = true;

    } break;
    default:
      break;
    }
    if (is_escaped_)
      elem.data = token_t::identifier{.name{view}};

    push_token(std::move(elem));
  }

  MJZ_CX_LEX_FN void push_this_token(token_t &&elem) noexcept {
    bool is_nothing_ =
        is_nothing(elem.expr) && elem.expr.state != keyword_e::eof_token;
    if (dont_earse_nothing) {
      if (is_nothing_ || elem.expr.state == keyword_e::backslash_token) {
        elem.expr.expr_index = all_text_groups.size();
        elem.data = token_t::litteral{.content{astr_content(elem.expr)}};
        all_text_groups.push_back(std::move(elem));
        return;
      } else {
        elem.expr.expr_index = all_text_groups.size();
        all_text_groups.push_back(elem);
      }
    } else {

      if (is_nothing_)
        return;
    }
    elem.expr.expr_index = expr_index_count();
    text_groups.push_back(std::move(elem));
  }
  MJZ_CX_LEX_FN token_t pop_behind() noexcept {
    asserts(asserts.assume_rn, !!expr_index_count());
    token_t t = std::move(text_groups.back());
    text_groups.pop_back();
    if (dont_earse_nothing) {
      all_text_groups.pop_back();
    }
    return t;
  }

  MJZ_CX_LEX_FN void pair_up_open_close() noexcept {

    std::vector<uintlen_t> &index_open_stack =
        index_open_back[open_range_v.size()];

    for (auto &tkn : text_groups) {
      if (+(tkn.expr.family & operator_family_e::opening)) {
        index_open_back[*opening_to_index_fn(tkn.expr.state)].push_back(
            tkn.expr.expr_index);
        index_open_stack.push_back(tkn.expr.expr_index);
      }
      if (+(tkn.expr.family & operator_family_e::closing)) {
        auto &iop = index_open_back[*closing_to_index_fn(tkn.expr.state)];
        if (iop.size()) {
          text_groups[iop.back()].data =
              token_t::tkn_pair{.corresponding = tkn.expr.expr_index};
          tkn.data = token_t::tkn_pair{.corresponding = iop.back()};
          if (index_open_stack.back() != iop.back()) {
            MJZ_UNUSED auto bounds_ = set_line_bounds_to(tkn.expr.line);
            error(" close did not match the open used  "_view);
          }

          iop.pop_back();
          index_open_stack.pop_back();
        } else {
          MJZ_UNUSED auto bounds_ = set_line_bounds_to(tkn.expr.line);
          error(" close does not correspond to any open "_view);
        }
      }
    }
    for (auto &iop : index_open_back) {
      for (uintlen_t bad_open : iop) {
        MJZ_UNUSED auto bounds_ =
            set_line_bounds_to(text_groups[bad_open].expr.line);
        error(" open does not correspond to any close "_view);
      }
      iop.clear();
    }
  }
  MJZ_CX_LEX_FN void push_token(token_t &&elem) noexcept {
    MJZ_UNUSED auto bounds_ = set_text_bounds_to(elem.expr);
    push_this_token(std::move(elem));
    lit_dot_pushed();
    combine_float_pushed(0);
    lit_cnt_pushed();
    lit_ellipsis_pushed();
    dub_semicolons_pushed();
  }

  MJZ_CX_LEX_FN uintlen_t expr_index_count() const noexcept {
    return text_groups.size();
  }
  MJZ_CX_LEX_FN token_t &group_behind(uintlen_t i = 0) noexcept {
    asserts(asserts.assume_rn, i < expr_index_count());
    return *((&text_groups.back()) - i);
  }

  MJZ_CX_LEX_FN std::optional<uint8_t>
  may_pre_raidex(unprocessed_token_t tok) noexcept {
    switch (tok.expr_kind) {
    case expr_t::numbry_dec_kind:
      return 10;
    case expr_t::numbry_bin_kind:
      return 2;
    case expr_t::numbry_hex_kind:
      return 16;
    case expr_t::numbry_oct_kind:
      return 8;
    default:
      return {};
    };
  }

  struct text_itteral_t {
    lexer_t &base;
    std::span<const char> text_view{};
    const char *txt_beg{};
    const char *begin{};
    const char *end{};
    const char *ptr{};
    const char *cursor{};
    char *buf_ptr{};
    MJZ_CX_FN text_itteral_t(lexer_t &base_) noexcept
        : base{base_}, txt_beg{base_.file_view.data()}, begin{txt_beg +
                                                              base_.text_begin},
          end{txt_beg + base_.next_line_pos}, ptr{begin}, cursor{begin} {}
    MJZ_CX_FN bool error(sview_t err, bool soft) noexcept {
      std::ignore = base.set_text_range_to(uintlen_t(cursor - txt_beg),
                                           uintlen_t(ptr - txt_beg), false);
      base.error(err);
      if (!soft) {
        std::ignore = base.set_text_range_to(uintlen_t(begin - txt_beg),
                                             uintlen_t(end - txt_beg), false);
        base.next(expr_t::idk_kind);
        cursor = ptr;
      } else if (cursor != ptr) {
        ptr = ++cursor;
      }
      return soft;
    }

    MJZ_CX_FN bool sacn() noexcept {
      if (ptr == end) {
        cursor = begin;
        ptr = begin + 1;
        return error("literal must be terminated within line"_view, false);
      }
      if (*ptr == '\\')
        return sacn_escaped();
      if (*ptr == *begin)
        return sacn_termi();
      cursor = ptr;
      while (ptr != end && *begin != *ptr && *ptr != '\\')
        ptr++;
      std::span<const char> ret{cursor, ptr};
      cursor = ptr;
      return append_raw(ret.data(), ret.size());
    }
    MJZ_CX_FN bool sacn_termi() noexcept {
      token_t elem{};
      cursor = ++ptr;
      base.text_end = uintlen_t(ptr - txt_beg);
      base.text_begin = uintlen_t(begin - txt_beg);
      flush();
      base.next(*begin == '\"' ? expr_t::double_litteral_kind
                               : expr_t::single_litteral_kind);
      base.lit_buf.clear();
      return false;
    }
    MJZ_CX_FN bool append_raw(const char *ptr_, uintlen_t len) noexcept {
      if (buf_ptr)
        return append_buf(ptr_, len);
      if (text_view.size())
        return append_buf(ptr_, len);
      text_view = std::span<const char>{ptr_, len};
      return true;
    }
    MJZ_CX_FN bool consume() {
      cursor = ++ptr;
      while (sacn())
        ;
      return true;
    }

    MJZ_CX_FN bool sacn_escaped_unicode(uintlen_t len) noexcept {
      cursor = ptr;
      while (ptr != end) {
        if (!is_hex_char_fn(*ptr++)) {
          if (len == 4) {
            return error(
                " expected 4 hexadecimal digits after u , got non hex digits  "_view,
                true);
          }
          return error(
              " expected 8 hexadecimal digits after U , got non hex digits "_view,
              true);
        }
        if (uintlen_t(ptr - cursor) != len) {
          continue;
        }
        if (auto opt = byte_traits_t<version_v>::to_integral<uint32_t>(
                cursor, len, 16)) {
          MJZ_RAII_RELEASE { cursor = ptr; };
          return append_unicode(*opt);
        }
        break;
      }
      if (len == 4) {
        return error(
            " expected 4 hexadecimal digits after u and before end of literal  "_view,
            true);
      }
      return error(
          " expected 8 hexadecimal digits after U and before end of literal "_view,
          true);
    }
    // https://en.cppreference.com/w/cpp/language/escape
    MJZ_CX_FN bool sacn_escaped() noexcept {
      ptr = cursor + 1;
      if (ptr == end) {
        return error("Escape sequence did not end well"_view, true);
      }
      char t{};
      switch (*ptr) {
      case '\'':
        t = '\'';
        break;
      case '\"':
        t = '\"';
        break;
      case '\\':
        t = '\\';
        break;
      case '?':
        t = '\?';
        break;
      case 'a':
        t = '\a';
        break;
      case 'b':
        t = '\b';
        break;
      case 'f':
        t = '\f';
        break;
      case 'n':
        t = '\n';
        break;
      case 'r':
        t = '\r';
        break;
      case 't':
        t = '\t';
        break;
      case 'v':
        t = '\v';
        break;
      };
      if (t) {
        cursor = ++ptr;
        return append_buf(t);
      }
      t = *ptr++;
      if (is_oct_char_fn(t)) {
        if (is_opt_fnfn(is_oct_char_fn)(ahead(0))) {
          if (is_opt_fnfn(is_oct_char_fn)(ahead(1))) {
            int32_t i32_ =
                int32_t(t) * 64 + 8 * int32_t(*ptr) + (ptr[1]) - '0' * (73);

            if (uint8_t(i32_) != i32_) {
              error(
                  " octal escape sequence byte was outside [0,256) range e.g  more than \\377 "_view,
                  true);
            }
            t = char(uint8_t(i32_));
            ptr += 2;
            cursor = ptr;
            return append_buf(t);
          }
          t = char(int32_t(t) * 8 + *ptr - '0' * 9);
          ptr += 1;
          cursor = ptr;
          return append_buf(t);
        }
        t -= '0';
        cursor = ptr;
        return append_buf(t);
      }
      switch (t) {
      case 'U':
        return sacn_escaped_unicode(8);
        MJZ_FALLTHROUGH;
      case 'u':
        return sacn_escaped_unicode(4);
        MJZ_FALLTHROUGH;
      case 'o':
        MJZ_FALLTHROUGH;
      case 'x':
        MJZ_FALLTHROUGH;
      case 'N':
        return error(
            "NAMED Numeric escape sequences and \\x are not supported well, or escape did not end well "_view,
            true);
      default:
        return error("invalid escape sequence"_view, true);
      };
    }

    MJZ_CX_FN bool append_buf(const char c) noexcept {
      return append_buf(&c, 1);
    }
    MJZ_CX_FN bool append_unicode(uint32_t ch) noexcept {
      const int bw = int(std::bit_width(ch));
      std::array<uint8_t, 4> ret{};
      auto &[ch0, ch1, ch2, ch3] = ret;
      uintlen_t n = 1;
      n += 7 < bw;
      n += 11 < bw;
      n += 16 < bw;

      ch0 = uint8_t(ch >> 18);
      ch1 = uint8_t(ch >> 12);
      ch2 = uint8_t(ch >> 6);
      ch3 = uint8_t(ch);
      uint32_t u32 = (std::bit_cast<uint32_t>(ret) & 0x3F3F3F3F) | 0x80808080;
      if constexpr (std::endian::big == std::endian::native) {
        u32 <<= (4 - n) * 8;
      } else {
        u32 >>= (4 - n) * 8;
      }
      ret = std::bit_cast<std::array<uint8_t, 4>>(u32);
      ch0 |= uint8_t(uint8_t(-1) << (8 - n));
      ch0 = branchless_teranary(n == 1, uint8_t(ch), ch0);
      if (0xd800 <= ch && ch <= 0xdfff) {
        return error(" unicode escape refers to a surrogate code point "_view,
                     true);
      }
      if (21 < bw || 0x10FFFF < ch) {
        return error(" unicode code point exceeds U+10FFFF "_view, true);
      }
      auto bf = make_bitcast(ret);
      return append_buf(bf.data(), n);
    }
    MJZ_CX_FN std::optional<char> ahead(uintlen_t i) const noexcept {
      if (i < uintlen_t(end - ptr)) {
        return ptr[i];
      }
      return {};
    }

    MJZ_CX_FN bool append_buf(const char *ptr_, uintlen_t len) noexcept {
      if (text_view.size()) {
        append_buf_impl(text_view.data(), text_view.size());
        text_view = std::span<const char>();
      }
      return append_buf_impl(ptr_, len);
    }
    MJZ_CX_FN bool append_buf_impl(const char *ptr_, uintlen_t len) noexcept {
      if (!buf_ptr) {
        buf_ptr = base.text_buffer.data();
      }
      if (!len)
        return true;
      if (len + uintlen_t(buf_ptr - base.text_buffer.data()) >=
          base.text_buffer.size())
        MJZ_IS_UNLIKELY { return flush_buffer(ptr_, len); }
      memcpy(buf_ptr, ptr_, len);
      buf_ptr += len;
      return true;
    }
    MJZ_CX_FN bool flush_buffer(const char *ptr_, uintlen_t len) noexcept {
      auto &lit_buf_ = base.lit_buf;

      if (!buf_ptr) {
        buf_ptr = base.text_buffer.data();
      }
      auto delen = len + uintlen_t(buf_ptr - base.text_buffer.data());
      if (delen) {

        char *reserve_ptr = lit_buf_.reserve_data_with_char_unsafe_impl_(
            delen, uintlen_t(-1), 0);

        asserts(!!reserve_ptr);
        std::ranges::copy(std::array{std::span<const char>(ptr_, len),
                                     std::span<const char>(
                                         base.text_buffer.data(), buf_ptr)} |
                              std::views::join,
                          reserve_ptr);
      }
      buf_ptr = base.text_buffer.data();
      return true;
    }
    MJZ_CX_FN void flush() noexcept {
      if (text_view.size()) {
        base.lit_buf = base.astr_range(uintlen_t(text_view.data() - txt_beg),
                                       text_view.size());
      }
      flush_buffer(nullptr, 0);
    }
  };

  MJZ_CX_LEX_FN bool quote() noexcept {
    if (!is_opt_fnfn(is_quote_fn)(ahead()))
      return false;
    return text_itteral_t{*this}.consume();
  }

  MJZ_CX_LEX_FN result_t<token_t::data_type_t>
  format_numeric_left_unresolved(str_t &view,
                                 std::optional<uint8_t> rdx_) noexcept {
    bool let_pre0 = !rdx_;

    uint8_t raidex = rdx_ ? *rdx_ : 10;
    token_t::numeral resolved_data{};
    if (view[0] == '0') {
      auto opt = view[1];
      if (!opt) {
        view.clear();
        return token_t::zero_numeral();
      }
      if (let_pre0) {
        switch (*opt) {
        case 'x':
          raidex = 16;
          break;
        case 'X':
          raidex = 16;
          break;
        case 'b':
          raidex = 2;
          break;
        case 'D':
          raidex = 10;
          break;
        case 'd':
          raidex = 10;
          break;
        case 'B':
          raidex = 2;
          break;
        case 'o':
          raidex = 8;
          break;
        case 'O':
          raidex = 8;
          break;
        default:
          return std::unexpected(merr_t{
              .err{
                  " invalid numeral prefix,  0o1234567 (O) for octal ,0D123456789 (D) for Decimal ( optional prefix) , 1010 (B) for binary 0xDEAD01239 (X) for  hexedecimal "_str},
              .loc{.file = file}});
          break;
        };
        view.as_substring(2, uintlen_t(-1));
      }
    }
    bool unresolved{false};
    bool seperators{};
    uintlen_t data_index{};
    uintlen_t resolved_index{};
    if (raidex == 16) {
      for (char c : view) {
        bool s = is_seperator_fn(c);
        seperators |= s;
        unresolved |= !(is_hex_char_fn(c) || s);
        resolved_index += !unresolved;
        data_index += !unresolved && !s;
      }
    } else {
      for (char c : view) {
        bool s = is_seperator_fn(c);
        seperators |= s;
        unresolved |= !(('0' <= c && c < '0' + raidex) || s);
        resolved_index += !unresolved;
        data_index += !unresolved && !s;
      }
    }
    str_t resolved_view = view(0, resolved_index);
    view.as_substring(resolved_index, uintlen_t(-1));
    bool too_big = 1024 < data_index;
    too_big |= raidex == 8 && 342 < data_index;
    too_big |= raidex == 10 && 309 < data_index;
    too_big |= raidex == 16 && 256 < data_index;
    auto &u{big_uint_};
    if (too_big) {
      error(" numeral is larger than 1024 bits wide "_view);
      return token_t::zero_numeral();
    }
    if (seperators) {
      uintlen_t j{};
      for (char c : resolved_view) {
        if (is_seperator_fn(c))
          continue;
        text_buffer.data()[j++] = c;
      }
      asserts(j == data_index);
      auto dv = dview_t(text_buffer.data(), j);
      u.unchecked_from_ascii(dv, raidex);
    } else {
      u.unchecked_from_ascii(resolved_view, raidex);
    }
    if (u.nth_word(16)) {
      error(
          " numeral is larger than 1024 bits wide ( but very close to it ) "_view);
      return token_t::zero_numeral();
    }

    resolved_data.data = uint1024_t(u).words;

    switch (raidex) {
    case 2:
      return token_t::bin_numeral(std::move(resolved_data));
    case 16:
      return token_t::hex_numeral(std::move(resolved_data));
    case 10:
      return token_t::dec_numeral(std::move(resolved_data));
    case 8:
      return token_t::oct_numeral(std::move(resolved_data));
    case 0:
      return token_t::zero_numeral(std::move(resolved_data));
    default:
      asserts.unreachable();
    }
    asserts.unreachable();
  }
  MJZ_CX_LEX_FN void expo_push_postfixed(token_t &&expo,
                                         token_t &org_tok) noexcept {
    str_t view = astr_content(expo.expr);
    org_tok.data = token_t::identifier_alike{.name{astr_content(org_tok.expr)}};
    expo.data = token_t::identifier_alike{.name{view}};

    expo.expr.as_morphed(keyword_e::number_token);

    if (auto opt =
            format_numeric_left_unresolved(view, may_pre_raidex(expo.expr))) {
      if (view.size()) {
        token_t tok{expo};
        expo.data = *std::move(opt);
        asserts(asserts.assume_rn, view.size() < expo.expr.line.content.n);
        expo.expr.line.content.n -= view.size();
        uintlen_t sz9 = expo.expr.line.content.n;
        was_space = false;
        was_line = false;
        push_this_token(std::move(expo));
        tok.expr.line.content.i += sz9;
        tok.expr.line.content.n = view.size();
        char ch_ = *view[0];

        tok.expr.as_morphed(keyword_e::identifier_token);
        tok.data = token_t::identifier{.name{astr_content(tok.expr)}};
        if (is_numeric_char_fn(ch_) || is_seperator_fn(ch_)) {
          MJZ_UNUSED auto bounds_ = set_text_bounds_to(tok.expr);
          error("  floating got terminated unexpectedly   "_view);
        }
        push_this_token(std::move(tok));
      } else {
        push_this_token(std::move(expo));
      }
    } else {
      error(std::move(opt).error().err);

      push_this_token(std::move(expo));
    }
  }
  MJZ_CX_LEX_FN void combine_float_pushed(uintlen_t i) noexcept {
    if (expr_index_count() < 2 + i) {
      return;
    }

    keyword_e secondkw = group_behind(1 + i).expr.state;
    keyword_e thirdkw = group_behind(0 + i).expr.state;
    bool bad_as_match = (was_space || was_line);

    if (secondkw == keyword_e::number_token &&
        thirdkw == keyword_e::identifier_token && !bad_as_match) {
      auto &org_tok = group_behind(+i);
      auto name_ = as_content(org_tok.expr);
      if (name_[0] == 'e' || name_[0] == 'E' || name_[0] == 'p' ||
          name_[0] == 'P') {
        if (1 < name_.size()) {
          if (is_numeric_char_fn(*name_[1])) {
            token_t expo = org_tok;
            expo.expr.line.content.i++;
            expo.expr.line.content.n--;
            org_tok.expr.line.content.n = 1;
            org_tok.expr.as_implicit(keyword_e::litexp_pos_token);

            return expo_push_postfixed(std::move(expo), org_tok);
          }
        } else {
          last_incomplete_group_begin = text_begin;
          last_incomplete_group_end = text_end;
          org_tok.expr.as_implicit(keyword_e::incomplete1_floating_token);
          return;
        }
      }
    }

    if (last_incomplete_group_begin == last_incomplete_group_end)
      return;

    if (expr_index_count() < 3 + i) {
      return;
    }

    keyword_e firstkw = group_behind(2 + i).expr.state;

    bool must_match = firstkw == keyword_e::incomplete1_floating_token ||
                      secondkw == keyword_e::incomplete1_floating_token;
    if (must_match && bad_as_match) {
      MJZ_UNUSED auto bounds_ = set_text_range_to(
          last_incomplete_group_begin, last_incomplete_group_end, true);
      error(" floating literal must not be seperated by spaces"_view);
      last_incomplete_group_begin = last_incomplete_group_end;
      return;
    }

    if (firstkw == keyword_e::incomplete1_floating_token &&
        secondkw == keyword_e::incomplete2_floating_token) {

      if (group_behind().expr.state != keyword_e::number_token) {
        MJZ_UNUSED auto bounds_ = set_text_range_to(
            last_incomplete_group_begin, last_incomplete_group_end, true);
        error(" floating literal must not be seperated by spaces"_view);

        last_incomplete_group_begin = last_incomplete_group_end;
        return;
      }
      token_t expo = pop_behind();
      last_incomplete_group_begin = last_incomplete_group_end;

      bool pos_ = as_content(pop_behind().expr).front() != '-';
      auto &org_tok = group_behind(0 + i);
      org_tok.expr.line.content.n = 2;
      org_tok.expr.as_implicit(pos_ ? keyword_e::litexp_pos_token
                                    : keyword_e::litexp_neg_token);
      expo_push_postfixed(std::move(expo), org_tok);

      return;
    }
    if (secondkw == keyword_e::incomplete1_floating_token) {
      if (thirdkw != keyword_e::add_token && thirdkw != keyword_e::sub_token) {
        error(" expected +/- in exponent of floating literal "_view);
        last_incomplete_group_begin = last_incomplete_group_end;
        return;
      }

      auto &org_tok = group_behind(0 + i);
      org_tok.expr.as_implicit(keyword_e::incomplete2_floating_token);
      last_incomplete_group_end = text_end;
      return;
    }

    //   NUM SPECIAL-identifier -> litexp_token

    //   NUM ('e'|'E'|'p'|'P') ('+'|'-') numeral  ==>

    //   NUM ('e'|'E'|'p'|'P') -> incomplete1_floating_token

    // NUM incomplete1_floating_token ('+'|'-') ->
    // incomplete2_floating_token

    // incomplete1_floating_token incomplete2_floating_token numeral ->
    // litexp_token

    return;
  }

  MJZ_CX_LEX_FN parser_ns::AST_base_t
  group_behind_as_node(uintlen_t i = 0) noexcept {
    return {{lexer_ns::token_info_t{group_behind(i).expr}}};
  }
  MJZ_CX_LEX_FN void dub_semicolons_pushed() noexcept {
    if (!will_dub_semicolons || expr_index_count() < 3)
      return;

    bool prev_semi =
        group_behind_as_node(2).state == keyword_e::semicolon_token;
    bool is_close = group_behind_as_node(1).is_closing();
    bool good_token = group_behind_as_node().can_insert_implicit_semi_before();
    bool dub_semi = good_token && is_close && prev_semi;
    if (!dub_semi)
      return;
    token_t &token = group_behind(1);
    token_t &closing = group_behind(0);
    token_t next_tok = std::exchange(closing, token_t(token));
    token.expr.as_implicit(keyword_e::semicolon_token);

    std::swap(closing, token);

    closing.expr.expr_index = next_tok.expr.expr_index;
    push_this_token(std::move(next_tok));
  }

  MJZ_CX_LEX_FN void lit_cnt_pushed() noexcept {
    if (expr_index_count() < 2)
      return;

    token_t &token = group_behind(0);
    if (+(group_behind(1).expr.family & operator_family_e::literal) &&
        parser_ns::is_atom(token.expr.family)) {
      token_t next_tok = token;

      token.expr.as_implicit(keyword_e::litcnt_token);
      push_this_token(std::move(next_tok));
    }
  }
  MJZ_CX_LEX_FN void lit_ellipsis_pushed() noexcept {
    if (expr_index_count() < 2)
      return;

    token_t &token = group_behind();
    token_t &before = group_behind(1);
    bool ra = parser_ns::is_atom(before.expr.family);
    bool la = parser_ns::is_atom(token.expr.family);

    bool rea = before.expr.state == keyword_e::reli_token;
    bool re = before.expr.state == keyword_e::ellipsis_token;
    bool le = token.expr.state == keyword_e::ellipsis_token;

    auto mutate = [](auto &expr, keyword_e kw) noexcept {
      expr.as_implicit(kw);
    };
    if (rea && la) {
      mutate(before.expr, keyword_e::meli_token);
    }
    if (ra && le) {
      mutate(token.expr, keyword_e::reli_token);
    }
    if (re && la) {
      mutate(before.expr, keyword_e::leli_token);
    }
    if (re && !la) {
      before.expr.family |= operator_family_e::literal;
    }
    if (re || le || rea) {
      std::ignore = 0;
    }
  }

  MJZ_CX_LEX_FN void lit_dot_pushed() noexcept {
    if (expr_index_count() < 3)
      return;
    auto &n1 = group_behind(2).expr;
    auto &d = group_behind(1).expr;
    auto &n2 = group_behind(0).expr;
    if (d.state == keyword_e::litdot_token)
      return;
    bool good{true};
    good &= expr_t::numbry_dec_kind <= n1.expr_kind &&
            n1.expr_kind <= expr_t::numbry_kind;
    good &= expr_t::numbry_dec_kind <= n2.expr_kind &&
            n2.expr_kind <= expr_t::numbry_kind;
    good &= d.state == keyword_e::dot_token;
    index_range_t n1s{n1.line.content};
    index_range_t ds{d.line.content};
    index_range_t n2s{n2.line.content};
    good &= n1s.i + n1s.n + ds.n == n2s.i;
    bool good2 = d.expr_kind == expr_t::litdot_kind;
    asserts(good == good2);
    if (!good) {
      return;
    }

    if (+((n2.family | n1.family) & operator_family_e::escaped)) {
      MJZ_UNUSED auto bounds_ = set_text_bounds_to(d);
      error(" cant escape floating point "_str);
    }
    d.as_implicit(keyword_e::litdot_token);
  }
  MJZ_CX_FN void lex_reserve(float reserve_mult = 1.5) noexcept {
    uintlen_t sz = uintlen_t(file_view.size() * reserve_mult);
    if (dont_earse_nothing) {
      all_text_groups.reserve(sz / 4);
    }
    text_groups.reserve(sz / 8);
    line_groups.reserve(sz / 32);

    index_open_back[open_range_v.size()].reserve(sz / 64);
    index_open_back[*opening_to_index_fn(keyword_e::left_box_token)].reserve(
        sz / 2048);
    index_open_back[*opening_to_index_fn(keyword_e::left_banana_token)].reserve(
        sz / 1024);
    index_open_back[*opening_to_index_fn(keyword_e::left_splice_token)].reserve(
        sz / 2048);
    index_open_back[*opening_to_index_fn(keyword_e::left_smiley_token)].reserve(
        sz / 2048);
    index_open_back[*opening_to_index_fn(keyword_e::left_square_token)].reserve(
        sz / 256);
    index_open_back[*opening_to_index_fn(keyword_e::left_curly_token)].reserve(
        sz / 256);
    index_open_back[*opening_to_index_fn(keyword_e::left_paren_token)].reserve(
        sz / 128);
  }
  MJZ_CX_FN void lex_run() noexcept { process(); }
};

MJZ_CX_FN lexer_output_base_t eval_lex_file(const file_t &file,
                                            output_config_t config) noexcept {

  lexer_t lexer_{file};
  static_cast<output_config_t &>(lexer_) = config;
  {
    MJZ_DO_PROFILE(" lexer reserve ");
    lexer_.lex_reserve();
  }
  {
    MJZ_DO_PROFILE(" lexer run ");
    lexer_.lex_run();
  }
  return lexer_;
}

}; // namespace mcc::lexer_ns

#endif // MJZ_MCC_SRC_LEXER_lexer_FILE_