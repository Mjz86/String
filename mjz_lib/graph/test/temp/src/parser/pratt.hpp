

#ifndef MJZ_MCC_SRC_PARSER_PRATT_FILE_
#define MJZ_MCC_SRC_PARSER_PRATT_FILE_
#include "../lexer/keyword.cipp"
#include "base.hpp"

namespace mcc::parser_ns {

struct scope_context_t;
struct keyword_spec_base_t;
struct conext_sensitive_t;

struct conext_sensitive_spec_base_t {

  MJZ_CX_FN virtual void visit(scope_context_t &, conext_sensitive_t &,
                               uintlen_t nodes_index) const noexcept;

  MJZ_CX_FN conext_sensitive_spec_base_t() noexcept = default;
  MJZ_CX_FN virtual ~conext_sensitive_spec_base_t() noexcept = default;
};

// change once your done with MVP mode via a bigger stack size
constexpr static inline uintlen_t max_AST_tree_depth_v{128};

struct scope_context_t : parser_lex_base_t {
  uintlen_t remain_depth{max_AST_tree_depth_v};

  MJZ_CX_FN success_t format_AST_tkn_mcc_parser_impl_(
      formatter_type_t<mcc::version_v, std::span<const mcc::lexer_ns::token_t>>,
      const AST_node_t &, format_context_t<mcc::version_v> &ctx) const noexcept;
  MJZ_CX_FN success_t format_AST_mcc_parser_impl_(
      formatter_type_t<mcc::version_v, std::span<const mcc::lexer_ns::token_t>>,
      format_context_t<mcc::version_v> &ctx) const noexcept;
  MJZ_CX_FN void proccess_ast() noexcept {
    token_parent = token_grand_parent = lex_tokens.size() - 1;
    uintlen_t old_pos_{};
    while (ahead()) {
      old_pos_ = pos();
      add_child_to(processed_nodes, ast_parse_statement());
      if (old_pos_ == pos()) {
        error("could not parse token as a statement"_view);
        advance();
      }
    }
    if (errors.size()) {
      error(AST_node_t(), format(" {} parsing errors generated in file  "_fmt,
                                 errors.size()));
    }
  }

  struct recurse_garud_t {
    MJZ_NO_MV_NO_CPY(recurse_garud_t);
    bool good{};
    uintlen_t prev_i{};
    uintlen_t prev_d{};
    scope_context_t *This{};
    MJZ_CX_FN recurse_garud_t(scope_context_t *This_) noexcept : This{This_} {
      prev_i =
          std::exchange(This->token_grand_parent,
                        std::exchange(This->token_parent, This->token_pos - 1));
      prev_d = This->remain_depth;
      if (!This->remain_depth)
        return;
      if (!--This->remain_depth) {
        This->error(This->at_exact(This->token_parent),
                    "syntax error, too many recursive expressions "_view);
      } else {
        good = true;
      }
    }
    MJZ_CX_FN ~recurse_garud_t() noexcept {
      This->token_grand_parent =
          std::exchange(This->token_parent, uintlen_t(prev_i));
      This->remain_depth = prev_d;
    }
    MJZ_CX_FN explicit operator bool() { return good; }
  };

  MJZ_CX_FN void context_pass() noexcept;

  MJZ_CX_FN void context_visit(conext_sensitive_t &,
                               uintlen_t nodes_index) noexcept;
  using context_essentials_t =
      tuple_t<const AST_node_t &, ast_node_context_t &, const uintlen_t,
              ast_node_context_t &,
              const std::ranges::iota_view<mjz::uintlen_t, mjz::uintlen_t>>;

  MJZ_CX_FN context_essentials_t
  context_essentials(uintlen_t nodes_index) noexcept;

  MJZ_CX_FN context_essentials_t
  context_default(uintlen_t nodes_index) noexcept;

  MJZ_CX_FN void context_visit_id(conext_sensitive_t &,
                                  uintlen_t nodes_index_id) noexcept;

  MJZ_CX_FN void
  context_visit_ids(conext_sensitive_t &,
                    const std::ranges::iota_view<mjz::uintlen_t, mjz::uintlen_t>
                        &nodes_index_ids) noexcept;

  MJZ_CX_FN conext_sensitive_t root_entry_act() noexcept;
  MJZ_CX_FN void root_exit_act(conext_sensitive_t &) noexcept;
  //////////

  MJZ_CX_FN AST_node_t
  ast_parse_one_prefix(bind_power_t min_bind_power) noexcept {
    auto p = pop_ahead();
    if (!p)
      return p;
    return ast_parse_prefixes(p, min_bind_power);
  }

  ////////////
  MJZ_CX_FN AST_node_t ast_parse_prefix_impl_(AST_node_t &&lhs,
                                              bind_powers_t bp) noexcept {
    if constexpr (true) {
      return ast_parse_prefix_op(std::move(lhs), bp);
    }
    return error(std::move(lhs), "keyword unsupported as prefix"_view);
  }
  MJZ_CX_FN AST_node_t ast_parse_postfix_impl_(AST_node_t &&lhs,
                                               AST_node_t &&op,
                                               bind_powers_t bp) noexcept {

    if constexpr (true) {
      return ast_parse_postfix_op(std::move(lhs), std::move(op), bp);
    }

    return error(std::move(lhs), "keyword unsupported"_view);
  }

  MJZ_CX_FN AST_node_t ast_parse_binary_impl_(AST_node_t &&lhs, AST_node_t &&op,
                                              bind_powers_t bps) noexcept {

    if constexpr (true) {
      return ast_parse_binary_op(std::move(lhs), std::move(op), bps);
    }
    return error(std::move(lhs), "keyword unsupported"_view);
  }

  MJZ_CX_FN AST_node_t ast_parse_exprstmt_impl_(
      AST_node_t &&op, bind_powers_t bind_powers) noexcept {
    auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;
    op.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;
    if (!ahead() || ahead().state == keyword_e::semicolon_token ||
        (!ahead().is_atom() && !ahead().can_prefix())) {
      return op;
    }
    auto expr = ast_parse(min_bp);
    propagating_add_child_to(op, std::move(expr));
    return op;
  }

  MJZ_CX_FN AST_node_t ast_parse_opening_pop(bool implicit_semi) noexcept {
    AST_node_t op = ahead();
    if (!op.is_opening())
      error(AST_base_t(op), "  expected opening token "_view);
    advance();
    return ast_parse_opening(std::move(op), implicit_semi);
  }

  MJZ_CX_FN AST_node_t ast_parse_opening(AST_node_t &&op,
                                         bool implicit_semi) noexcept {
    auto close = lexer_ns::opening_to_closing_fn(op.state);
    if (!+close) {
      return error(AST_base_t(op), "  expected opening token "_view);
    }
    uintlen_t old_pos_{};

    bool sould_be_last{};
    if (auto p = get_pair(op)) {
      auto cor = *p;
      while (true) {
        auto h = ahead();
        old_pos_ = pos();
        if (!h || h.state == close)
          break;
        if (+(op.family & operator_family_e::closing)) {
          error(std::move(h), "open did not match corresponding close"_view);
          break;
        }
        if (cor <= token_pos) {
          return error(std::move(op),
                       "open skipped the corresponding close"_view);
        }
        if (sould_be_last) {
          error(
              std::move(h),
              " previous expression had no semicolon got continued with a statement "_view);
        }
        auto stmt_ = ast_parse_statement(true);
        sould_be_last =
            +stmt_.state && stmt_.state != keyword_e::semicolon_token;
        add_child_to(op, std::move(stmt_));
        if (old_pos_ == pos()) {
          error("could not parse token as a statement or an expression "_view);
          advance();
        }
      };
      if (token_pos != cor) {
        return error(std::move(op),
                     "open did not match the corresponding close"_view);
      }
    } else {
      return error(std::move(op),
                   "open did not have a corresponding close"_view);
    }

    if (ahead().state != close) {
      return error(std::move(op),
                   "open did not have a corresponding close"_view);
    }
    // } EOF => } ;

    advance();
    if (implicit_semi)
      return op;
    if (ahead().is_implicit(keyword_e::semicolon_token)) {

      advance();
    }
    return op;
  }

  MJZ_CX_FN AST_node_t
  ast_parse_statement(bool optional_smic = false,
                      bind_power_t min_bind_power = bind_powers_t::min_v,
                      bool is_optional = false) noexcept;
  MJZ_CX_FN AST_node_t ast_parse(bind_power_t min_bind_power,
                                 bool is_optional = false) noexcept;

  MJZ_CX_FN AST_node_t ast_parse_op(AST_node_t &&lhs,
                                    bind_power_t min_bind_power,
                                    bool is_optional = false) noexcept;

  MJZ_CX_FN AST_node_t ast_parse_prefixes(AST_node_t &&lhs,
                                          bind_power_t min_bind_power,
                                          bool is_optional = false) noexcept;
  MJZ_CX_FN AST_node_t ast_parse_infixes(AST_node_t &&lhs,
                                         bind_power_t min_bind_power,
                                         bool is_optional = true) noexcept;
  MJZ_CX_FN AST_node_t ast_parse_prefix_op(AST_node_t &&lhs,
                                           bind_powers_t bind_powers) noexcept;
  MJZ_CX_FN AST_node_t ast_parse_postfix_op(AST_node_t &&lhs, AST_node_t &&op,
                                            bind_powers_t bind_powers) noexcept;
  MJZ_CX_FN AST_node_t ast_parse_binary_op(AST_node_t &&lhs, AST_node_t &&op,
                                           bind_powers_t bind_powers) noexcept;

  MJZ_CX_FN AST_node_t ast_parse_exprstmt(AST_node_t &&lhs,
                                          bind_powers_t bp) noexcept;

  MJZ_CX_FN AST_node_t ast_parse_prefix(AST_node_t &&lhs,
                                        bind_powers_t bp) noexcept;

  MJZ_CX_FN AST_node_t ast_parse_postfix(AST_node_t &&lhs, AST_node_t &&op,
                                         bind_powers_t bp) noexcept;

  MJZ_CX_FN AST_node_t ast_parse_binary(AST_node_t &&lhs, AST_node_t &&op,
                                        bind_powers_t bp) noexcept;
};

struct keyword_spec_base_t {

  MJZ_CX_FN
  AST_node_t virtual ast_parse_prefix(scope_context_t &self_, AST_node_t &&lhs,
                                      bind_powers_t bp) const noexcept {
    return self_.ast_parse_prefix_impl_(std::move(lhs), bp);
  }
  MJZ_CX_FN
  AST_node_t virtual ast_parse_exprstmt(scope_context_t &self_,
                                        AST_node_t &&lhs,
                                        bind_powers_t bp) const noexcept {
    return self_.ast_parse_exprstmt_impl_(std::move(lhs), bp);
  }

  MJZ_CX_FN
  AST_node_t virtual ast_parse_postfix(scope_context_t &self_, AST_node_t &&lhs,
                                       AST_node_t &&op,
                                       bind_powers_t bp) const noexcept {
    return self_.ast_parse_postfix_impl_(std::move(lhs), std::move(op), bp);
  }

  MJZ_CX_FN
  AST_node_t virtual ast_parse_binary(scope_context_t &self_, AST_node_t &&lhs,
                                      AST_node_t &&op,
                                      bind_powers_t bps) const noexcept {
    return self_.ast_parse_binary_impl_(std::move(lhs), std::move(op), bps);
  }
  MJZ_CX_FN keyword_spec_base_t() noexcept = default;
  MJZ_CX_FN virtual ~keyword_spec_base_t() noexcept = default;
};

MJZ_CX_FN const keyword_spec_base_t *get_keyword_spec_of(keyword_e) noexcept;

constexpr const inline static keyword_spec_base_t keyword_spec_null_base{};
MJZ_CX_FN const keyword_spec_base_t &
get_ref_keyword_spec_of(keyword_e kw) noexcept {
  auto p = get_keyword_spec_of(kw);
  if (!p)
    p = &keyword_spec_null_base;
  return *p;
}

MJZ_CX_FN const conext_sensitive_spec_base_t *
    get_conext_sensitive_spec_of(keyword_e) noexcept;

constexpr const inline static conext_sensitive_spec_base_t
    conext_sensitive_spec_null_base{};
MJZ_CX_FN const conext_sensitive_spec_base_t &
get_refconext_sensitive_spec_of(keyword_e kw) noexcept {
  auto p = get_conext_sensitive_spec_of(kw);
  if (!p)
    p = &conext_sensitive_spec_null_base;
  return *p;
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_exprstmt(
    AST_node_t &&lhs, bind_powers_t bp) noexcept {
  MJZ_UNUSED recurse_garud_t rg{this};
  if (!rg)
    return std::move(lhs);

  return get_ref_keyword_spec_of(lhs.state).ast_parse_exprstmt(
      *this, std::move(lhs), bp);
}

MJZ_CX_FN AST_node_t
scope_context_t::ast_parse_prefix(AST_node_t &&lhs, bind_powers_t bp) noexcept {
  if (+(operator_family_e::exprstmt & lhs.family)) {
    return ast_parse_exprstmt(std::move(lhs), bp);
  }
  MJZ_UNUSED recurse_garud_t rg{this};
  if (!rg)
    return std::move(lhs);
  return get_ref_keyword_spec_of(lhs.state).ast_parse_prefix(
      *this, std::move(lhs), bp);
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_postfix(
    AST_node_t &&lhs, AST_node_t &&op, bind_powers_t bp) noexcept {

  MJZ_UNUSED recurse_garud_t rg{this};
  if (!rg)
    return std::move(lhs);
  return get_ref_keyword_spec_of(op.state).ast_parse_postfix(
      *this, std::move(lhs), std::move(op), bp);
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_binary(
    AST_node_t &&lhs, AST_node_t &&op, bind_powers_t bp) noexcept {

  MJZ_UNUSED recurse_garud_t rg{this};
  if (!rg)
    return std::move(lhs);
  return get_ref_keyword_spec_of(op.state).ast_parse_binary(
      *this, std::move(lhs), std::move(op), bp);
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_postfix_op(
    AST_node_t &&lhs, AST_node_t &&op, bind_powers_t bind_powers) noexcept {

  MJZ_UNUSED auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;
  if (op.is_opening()) {
    op.family &= freeze_fix_op_mask_v | operator_family_e::postfix;
    propagating_add_child_to(op, std::move(lhs));
    return ast_parse_opening(std::move(op), true);
  }

  auto binri_ = operator_family_e::binary_both_associative;
  if (binri_ != (op.family & binri_)) {

    op.family &= freeze_fix_op_mask_v | operator_family_e::postfix;
    propagating_add_child_to(op, std::move(lhs));
    return std::move(op);
  }
  op.family &= freeze_fix_op_mask_v | binri_;
  // both associative (e.g comma)
  if (!((binri_ & op.family & lhs.family) == binri_ && op.state == lhs.state)) {
    propagating_add_child_to(op, std::move(lhs));
  } else {
    propagating_add_children_to(op, std::move(lhs));
  }
  propagating_add_child_to(op, AST_node_t());
  return std::move(op);
}
MJZ_CX_FN AST_node_t scope_context_t::ast_parse_binary_op(
    AST_node_t &&lhs, AST_node_t &&op, bind_powers_t bind_powers) noexcept {

  auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;
  operator_family_e binri_ = operator_family_e::binary_both_associative;

  op.family &= freeze_fix_op_mask_v | binri_;
  if (op.is_opening()) {
    propagating_add_child_to(op, std::move(lhs));
    return ast_parse_opening(std::move(op), true);
  }
  AST_node_t rhs = ast_parse(r_bp);

  if ((binri_ & op.family & lhs.family) == binri_ && op.state == lhs.state) {
    // both associative (e.g comma)

    propagating_add_children_to(op, std::move(lhs));
  } else {
    propagating_add_child_to(op, std::move(lhs));
  }

  if ((binri_ & op.family & rhs.family) == binri_ && op.state == rhs.state) {
    // both associative (e.g comma)

    propagating_add_children_to(op, std::move(rhs));

  } else {
    propagating_add_child_to(op, std::move(rhs));
  }
  return std::move(op);
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_prefix_op(
    AST_node_t &&lhs, bind_powers_t bind_powers) noexcept {

  auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;
  if (lhs.is_opening()) {
    lhs.family &= freeze_fix_op_mask_v | operator_family_e::prefix;
    return ast_parse_opening(std::move(lhs), true);
  }
  auto rhs = ast_parse(r_bp);

  auto binri_ = operator_family_e::binary_both_associative;
  if (binri_ != (lhs.family & binri_)) {
    lhs.family &= freeze_fix_op_mask_v | operator_family_e::prefix;
    propagating_add_child_to(lhs, std::move(rhs));
    return std::move(lhs);
  }
  propagating_add_child_to(lhs, AST_node_t());
  lhs.family &= freeze_fix_op_mask_v | binri_;
  // both associative (e.g comma)
  if (!((binri_ & lhs.family & rhs.family) == binri_ &&
        lhs.state == rhs.state)) {
    propagating_add_child_to(lhs, std::move(rhs));
    return std::move(lhs);
  }
  propagating_add_children_to(lhs, std::move(rhs));
  return std::move(lhs);
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_statement(
    bool optional_smic, bind_power_t min_bind_power,
    bool is_optional) noexcept {
  if (ahead().state == keyword_e::semicolon_token) {
    AST_node_t smic = ahead();
    advance();
    return smic;
  }
  AST_node_t statement = ast_parse(min_bind_power, is_optional);
  if (!statement)
    return statement;
  if (optional_smic && (ahead().state != keyword_e::semicolon_token)) {
    return statement;
  }
  if (ahead().state != keyword_e::semicolon_token) {

    return error(std::move(statement),
                 "statement did not end with an expected semi colon ';' "_view);
  }
  AST_node_t smic = ahead();
  advance();
  add_child_to(smic, std::move(statement));
  return smic;
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_op(AST_node_t &&lhs,
                                                   bind_power_t min_bind_power,
                                                   bool is_optional) noexcept {
  if (lhs.is_keyop()) {
    auto opt = ast_parse_prefixes(std::move(lhs), min_bind_power, false);
    if (!opt)
      return opt;
    lhs = std::move(opt);
  }
  return ast_parse_infixes(std::move(lhs), min_bind_power, is_optional);
}
MJZ_CX_FN AST_node_t scope_context_t::ast_parse(bind_power_t min_bind_power,
                                                bool is_optional) noexcept {

  AST_node_t lhs = ahead();
  if (!lhs) {
    if (is_optional)
      return AST_node_t(keyword_e::none_token);
    return error(std::move(lhs), "syntax error, unexpected end of file"_view);
  }

  if (is_optional && !lhs.can_fix() && lhs.is_keyop()) {
    return AST_node_t(keyword_e::none_token);
  }

  advance();

  return ast_parse_op(std::move(lhs), min_bind_power, is_optional);
}

MJZ_CX_FN AST_node_t scope_context_t::ast_parse_prefixes(
    AST_node_t &&lhs, bind_power_t min_bp, bool is_optional) noexcept {
  auto bp = lhs.prefix_binding_power(min_bp);
  if (is_optional && !bp) {
    return std::move(lhs);
  }
  if (!bp) {

    if (!+(lhs.family & operator_family_e::closing))
      return error(std::move(lhs), "operator is not a prefix"_view);

    if (auto p = get_pair(lhs)) {
      MJZ_UNUSED scope_switcher_t ss1_{token_grand_parent, *p};
      return error(
          std::move(lhs),
          "the expression/statement betwen open and close is invalid "_view);
    } else {
      return error(std::move(lhs), "opening not found"_view);
    }
  }

  return ast_parse_prefix(std::move(lhs), *bp);
}
MJZ_CX_FN AST_node_t scope_context_t::ast_parse_infixes(
    AST_node_t &&lhs, bind_power_t min_bind_power, bool is_optional) noexcept {
  while (true) {
    AST_node_t op = ahead();
    if (!op)
      break;

    auto postfixed = op.postfix_binding_power();
    auto infixed = op.infix_binding_power();
    auto fixed = op.fix_binding_power();
    if (!postfixed && !infixed && !op.is_keyop()) {
      if (allow_ambigous_expr_expr)
        is_optional = ambigous_expr_expr = true;
      if (is_optional)
        return std::move(lhs);
      error(std::move(op), "syntax error, unexpected identifier"_view);
      lhs.as_ambigous();
      return std::move(lhs);
    }
    if (postfixed && infixed) {
      bool is_infix = [&]() noexcept {
        AST_node_t rhs = ahead(1);

        // ( A @@  (@ C))
        bool can_b_pre = !!rhs.can_prefix();

        // ((A @@) @ C)
        bool can_b_in = !!rhs.can_infix();
        if (!(can_b_pre || can_b_in)) {
          if (rhs.is_atom())
            return true;
          if (!rhs.is_keyop())
            return false;
          return false;
        }
        if (!can_b_pre) {
          return false;
        }
        if (!can_b_in) {
          return true;
        }
        bool paren_l = op.is_opening();
        bool paren_r = rhs.is_opening();
        if (paren_l && paren_r) {
          // expr (  (
          return true;
        } else if (paren_l) {
          // expr (  @
          return true;
        } else if (paren_r) {
          // expr @ (
          return true;
        }

        // !(rhs<lhs)

        auto binri_ = operator_family_e::binary_both_associative;
        auto rhs_fbp = rhs.fix_binding_power();
        bool is_binary_both_associative =
            (rhs.state == op.state &&
             (rhs.family & op.family & binri_) == binri_);
        if (is_binary_both_associative && rhs_fbp == fixed) {
          return false;
        }
        if (rhs_fbp == fixed)
          warning_confusion(
              op, rhs,
              " operator can be either a prefix or a postfix e.g  'x.. ..y'  , is it (x..(..y)) or ((x..)..y)  "_view);
        return !(rhs_fbp < fixed);
      }();

      if (is_infix) {
        postfixed = std::nullopt;
      } else {
        infixed = std::nullopt;
      }
    }
    bind_powers_t bps{};
    if (postfixed) {
      bps = *postfixed;
    } else if (infixed) {
      bps = *infixed;
    } else {
      break;
    }
    if (bps.lhs == min_bind_power)
      warning_confusion(lhs, op,
                        " operators have equal facing binding powers "_view);
    // rhs<lhs
    if (bps.lhs < min_bind_power) {
      break;
    }
    advance();
    AST_node_t val{AST_node_t(keyword_e::none_token)};
    if (postfixed) {
      val = ast_parse_postfix(std::move(lhs), std::move(op), bps);
    }
    if (infixed) {
      val = ast_parse_binary(std::move(lhs), std::move(op), bps);
    }
    if (!val)
      return val;
    lhs = std::move(val);
  };
  return lhs;
}

} // namespace mcc::parser_ns
#endif // MJZ_MCC_SRC_PARSER_PRATT_FILE_