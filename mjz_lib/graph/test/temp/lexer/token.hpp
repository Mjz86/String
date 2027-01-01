#ifndef MJZ_MCC_SRC_LEXER_token_FILE_
#define MJZ_MCC_SRC_LEXER_token_FILE_
#include "base.hpp"
#include "keywords.hpp"

namespace mcc::lexer_ns {
struct token_info_t {

  keyword_e state{};
  operator_family_e family{};

  MJZ_CX_FN void as_implicit(keyword_e kw) noexcept {
    as_morphed(kw);
    family |= operator_family_e::implicit_;
  }

  MJZ_CX_FN void as_morphed(keyword_e kw) noexcept {
    state = kw;
    family = key_to_families(state);
  }
};

MJZ_CX_FN bool is_nothing(keyword_e kw) noexcept {
  return kw == keyword_e::raw_comment_start_token ||
         kw == keyword_e::comment_start_token ||
         kw == keyword_e::line_comment_token || kw == keyword_e::eof_token ||
         kw == keyword_e::invalid_token || kw == keyword_e::newline_token ||
         kw == keyword_e::space_token || kw == keyword_e::none_token;
}
struct unprocessed_token_t : expr_t, token_info_t {

  MJZ_CX_FN void lexeme_alter() noexcept {
    if (+(family & operator_family_e::escaped)) {
      family &= (operator_family_e::identifier | operator_family_e::literal |
                 operator_family_e::escaped);
      family |= operator_family_e::identifier;
      return;
    }
    if (!+(family & operator_family_e::alternative)) {
      return;
    }
    MJZ_RAII_RELEASE { as_morphed(state); };
    using enum keyword_e;
    switch (state) {
    case kw_and_token:
      state = logical_and_token;
      break;
    case kw_bitand_eq_token:
      state = bitwise_and_assign_token;
      break;
    case kw_bitand_token:
      state = bitwise_and_token;
      break;
    case kw_bitor_token:
      state = pipe_token;
      break;
    case kw_compl_token:
      state = tilde_token;
      break;
    case kw_not_token:
      state = logical_not_token;
      break;
    case kw_not_eq_token:
      state = not_equal_token;
      break;
    case kw_or_token:
      state = logical_or_token;
      break;
    case kw_bitor_eq_token:
      state = or_assign_token;
      break;
    case kw_bitxor_token:
      state = caret_token;
      break;
    case kw_xor_token:
      state = logical_xor_token;
      break;
    case kw_bitxor_eq_token:
      state = xor_assign_token;
      break;
    case kw_or_eq_token:
      state = logical_or_eq_token;
      break;
    case kw_xor_eq_token:
      state = logical_xor_eq_token;
      break;
    case kw_and_eq_token:
      state = logical_and_eq_token;
      break;
    default:
      asserts.panic();
    }
    return;
  }
};
struct atom_data_t {
  struct litteral {
    enum what_e {
      none,
      raw,
      single_char,
      multi_char,
    };
    str_t content{};
    what_e what{};
  };

  struct identifier {
    str_t name{};
  };

  struct identifier_alike {
    str_t name{};
  };
  struct numeral {
    // uint1024_t
    std::array<uint64_t, 16> data;
  };

  struct bin_numeral : numeral {};
  struct hex_numeral : numeral {};
  struct dec_numeral : numeral {};
  struct oct_numeral : numeral {};
  struct zero_numeral : numeral {};

  struct tkn_pair {
    uintlen_t corresponding{};
  };

  using data_type_t =
      std::variant<std::monostate, tkn_pair, litteral, identifier,
                   identifier_alike, bin_numeral, hex_numeral, dec_numeral,
                   oct_numeral, zero_numeral>;
  data_type_t data{std::monostate{}};
};
struct token_t : atom_data_t {

  unprocessed_token_t expr{};
};

struct token_format_data_t {
  uintlen_t depth{};
  bool meta_data{};
  bool name_data{};
  bool content_data{};
  bool family_data{};
  bool verbose{};
  bool newlines{};
  bool expand_nothing{};
};
}; // namespace mcc::lexer_ns
namespace mjz::bstr_ns::format_ns {

template <partial_same_as<mcc::lexer_ns::token_t> T>
struct default_formatter_t<mcc::version_v, T, 15>
    : mcc::lexer_ns::token_format_data_t {
  MJZ_MCONSTANT(bool) no_perfect_forwarding_v = true;
  MJZ_MCONSTANT(bool) can_bitcast_optimize_v = true;
  MJZ_MCONSTANT(bool) can_have_cx_formatter_v = true;
  using sview_t = mcc::sview_t;
  using view_t = mcc::view_t;
  MJZ_CX_FN success_t parse(parse_context_t<mcc::version_v> &ctx) noexcept {
    using namespace mcc;
    using namespace lexer_ns;
    view_t view = ctx.view();
    uintlen_t pos = view.find_first_of(sview_t{"}"});
    if (pos == view.nops)
      return true;
    view = view(0, pos);
    if (view.contains('m'))
      meta_data = true;
    if (view.contains('n'))
      name_data = true;
    if (view.contains('c'))
      content_data = true;
    if (view.contains('f'))
      family_data = true;
    if (view.contains('v'))
      verbose = true;
    if (view.contains('l'))
      newlines = true;
    if (view.contains('e'))
      expand_nothing = true;

    /////
    if (ctx.advance_amount(pos))
      return true;
    return false;
  }
  MJZ_CX_FN success_t
  format(const mcc::lexer_ns::token_t &arg,
         format_context_t<mcc::version_v> &ctx) const noexcept {
    using namespace mcc;
    using namespace lexer_ns;
    if (meta_data) {
      expr_t expr = arg.expr;
      if (1 < expr.line.count) {
        if (!ctx.write(expr.line.count, " lines from:"_view, expr.line.index,
                       ",index:"_view, expr.expr_index, " "_view))
          return false;
      } else if (!ctx.write("line:"_view, expr.line.index, ",index:"_view,
                            expr.expr_index, " "_view))
        return false;
    }
    bool expand{true};
    if (is_nothing(arg.expr.state)) {
      expand = expand_nothing;
      if (arg.expr.state == keyword_e::eof_token) {
        if (!ctx.write("eof"_view)) {
          return false;
        }
        expand = false;

      } else if (!ctx.write("space/nothing "_view)) {
        return false;
      }
    }
    if (expand &&
        !std::visit(
            multilambda_t{
                [&](const token_t::litteral &selfl) noexcept {
                  if (name_data) {
                    if (selfl.what != token_t::litteral::none &&
                        !ctx.write("litteral "_view)) {
                      return false;
                    }
                  }
                  if (content_data)
                    if (!ctx.write("\""_view, selfl.content, "\""_view))
                      return false;
                  return true;
                },
                [&](const token_t::identifier &self) noexcept {
                  if (name_data) {
                    if (!ctx.write("identifier "_view))
                      return false;
                  }
                  if (content_data)
                    if (!ctx.write(self.name))
                      return false;
                  return true;
                },
                [&](const token_t::tkn_pair &self) noexcept {
                  auto txt = get_keyword_txt(arg.expr.state);
                  if (name_data) {
                    if (!ctx.write(is_mathy_view_fn(txt)
                                       ? "operator paired with "_view
                                       : "keyword paired with "_view,
                                   self.corresponding, " "_view))
                      return false;
                  }
                  if (content_data)
                    if (!ctx.write(txt))
                      return false;
                  return true;
                },
                [&](const token_t::identifier_alike &self) noexcept {
                  if (name_data) {
                    if (!ctx.write("special-semi-identifier "_view))
                      return false;
                  }
                  if (content_data)
                    if (!ctx.write(self.name))
                      return false;
                  return true;
                },

                [&](const token_t::numeral &self) noexcept {
                  if (name_data) {
                    if (!ctx.write("numeral "_view))
                      return false;
                  }
                  if (!content_data)
                    return true;
                  return basic_format_specs_t<version_v>{
                      .type = basic_format_specs_t<version_v>::type_e::Dec}
                      .template format_specs<const uint1024_t &>(
                          uint1024_t(self.data), ctx);
                },
                [&](std::monostate) noexcept {
                  auto txt = get_keyword_txt(arg.expr.state);
                  if (name_data) {
                    if (!ctx.write(is_mathy_view_fn(txt) ? "operator "_view
                                                         : "keyword "_view))
                      return false;
                  }
                  if (content_data)
                    if (!ctx.write(txt))
                      return false;
                  return true;
                },

            } // namespace mjz::bstr_ns::format_ns
            ,
            arg.data))
      return false;
    if (family_data &&
        !ctx.write(" "_view, format_families(arg.expr.family, verbose)))
      return false;

    if (newlines && !ctx.write("\n"_view))
      return false;
    return true;
  }
};
static_assert(is_formatted_c<mcc::lexer_ns::token_t, mcc::version_v>);

} // namespace mjz::bstr_ns::format_ns
#endif // MJZ_MCC_SRC_LEXER_token_FILE_