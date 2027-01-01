

#ifndef MJZ_MCC_SRC_PARSER_ASTFMT_FILE_
#define MJZ_MCC_SRC_PARSER_ASTFMT_FILE_
#include "pratt.hpp"
namespace mjz::bstr_ns::format_ns {

template <partial_same_as<mcc::parser_ns::scope_context_t> T>
struct default_formatter_t<mcc::version_v, T, 15>
    : formatter_type_t<mcc::version_v,
                       std::span<const mcc::lexer_ns::token_t>> {

  using sview_t = mcc::sview_t;
  using view_t = mcc::view_t;
  MJZ_CX_FN success_t
  format(const mcc::parser_ns::scope_context_t &arg,
         format_context_t<mcc::version_v> &ctx) const noexcept {
    return arg.format_AST_mcc_parser_impl_(*this, ctx);
  }
};
static_assert(is_formatted_c<mcc::parser_ns::scope_context_t, mcc::version_v>);

}; // namespace mjz::bstr_ns::format_ns
namespace mcc::parser_ns {

MJZ_CX_FN success_t scope_context_t::format_AST_tkn_mcc_parser_impl_(
    formatter_type_t<mcc::version_v, std::span<const mcc::lexer_ns::token_t>>
        self_,
    const AST_node_t &arg,
    format_context_t<mcc::version_v> &ctx) const noexcept {
  if (!ctx.out().multi_push_back('|', self_.formatter.depth, ctx.encoding()))
    return false;
  if (arg.is_lexical()) {
    mcc::lexer_ns::token_t tkn_ = lex_tokens[arg.token_index];
    tkn_.expr.family = arg.family;
    if (+(operator_family_e::implicit_ & arg.family)) {
      tkn_.data = std::monostate{};
      tkn_.expr.state = arg.state;
    }
    if (!self_.formatter.format(tkn_, ctx)) {
      return false;
    }

    ++self_.formatter.depth;
  } else {
    if (!ctx.write("none"_view))
      return false;
  }
  if (!self_.formatter.family_data &&
      !ctx.write(" "_view, format_families(arg.family & ~nothing_fix_op_mask_v,
                                           self_.formatter.verbose))) {
    return false;
  }

  if (!arg.is_tree())
    return true;
  if (!ctx.write(":\n"_view))
    return false;

  bool first{true};
  for (auto &&child : children_of(arg)) {
    if (!first && !ctx.write("\n"_view)) {

      return false;
    }
    first = false;

    if (!format_AST_tkn_mcc_parser_impl_(self_, child, ctx))
      return false;
  }
  return true;
}

MJZ_CX_FN success_t scope_context_t::format_AST_mcc_parser_impl_(
    formatter_type_t<mcc::version_v, std::span<const mcc::lexer_ns::token_t>>
        self_,
    format_context_t<mcc::version_v> &ctx) const noexcept {
  using namespace mcc;
  using namespace parser_ns;
  using namespace lexer_ns;
  return format_AST_tkn_mcc_parser_impl_(self_, processed_nodes, ctx);
}
}; // namespace mcc::parser_ns

#endif // MJZ_MCC_SRC_PARSER_ASTFMT_FILE_