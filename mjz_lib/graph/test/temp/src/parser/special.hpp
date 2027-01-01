#ifndef MJZ_MCC_SRC_PARSER_PRATT_SPECIAL_FILE_
#define MJZ_MCC_SRC_PARSER_PRATT_SPECIAL_FILE_
#include "pratt.hpp"

namespace mcc::parser_ns {
// fn if while do for
template <keyword_e> struct keyword_spec_t {};

template <>
struct keyword_spec_t<keyword_e::kw_fn_token> : keyword_spec_base_t {
  MJZ_CX_FN AST_node_t
  ast_parse_exprstmt(scope_context_t &self_, AST_node_t &&lhs,
                     bind_powers_t bind_powers) const noexcept override {

    lhs.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;
    auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;

    //   attr-spec  is   '#' '[...]'

    // pre   attr-spec? '(' identifier ';' conditional-expr')'
    // post   attr-spec? '(' conditional-expr ')'
    // requires   attr-spec? '('conditional-expr')'
    // ensures   attr-spec? '('conditional-expr')'

    //   attr-spec  =   '#' '[...]'

    //  contract-spec = ( ('pre'|'post'|'requires'|'ensures') attr-spec?

    //  '(...)')+ qualify-spec = qualifier-families* ('inside' '(...)')?
    //  attr-spec?

    //'fn'  'id'?   qualify-spec?   '[|...|]'? '[...]'? '(...)' ((':'|'=:')
    // very-tight-expr)? contract-spec? ('='? ( '{...}' | tighter-expr ))?

    AST_node_t current = self_.pop_ahead();

    //'id'?
    if (current.is_atom()) {
      self_.propagating_add_child_to(lhs, std::move(current));
      current = self_.pop_ahead();
    } else {
      self_.propagating_add_child_to(lhs, AST_node_t());
    }

    // qualifier-families* ('inside' '(...)')?
    AST_node_t qualifier_set{};
    while (+(current.family & operator_family_e::qualifiers)) {
      bool openable_qualifier =
          +(current.family & operator_family_e::binary_both_associative);
      if (openable_qualifier) {
        AST_node_t exprs_inside{self_.pop_ahead()};
        exprs_inside = self_.ast_parse_opening(std::move(exprs_inside), false);
        self_.propagating_add_child_to(current, std::move(exprs_inside));
      }
      self_.propagating_add_child_to(qualifier_set, std::move(current));
      current = self_.pop_ahead();
    };
    self_.propagating_add_child_to(lhs, std::move(qualifier_set));

    //( '##' '[ ... ]')?
    if (current.state == keyword_e::hashhash_token) {
      current = self_.pop_ahead();
      current = self_.ast_parse_opening(std::move(current), false);
      if (current.state != keyword_e::left_square_token) {
        current = self_.error(std::move(current),
                              "  expected #[attributes] got # "_view);
      }
      self_.propagating_add_child_to(lhs, std::move(current));
      current = self_.pop_ahead();
    } else {
      self_.propagating_add_child_to(lhs, AST_node_t());
    }

    // '[|...|]'?
    if (current.state == keyword_e::left_box_token) {
      current = self_.ast_parse_opening(std::move(current), false);
      self_.propagating_add_child_to(lhs, std::move(current));

      current = self_.pop_ahead();
    } else {
      self_.propagating_add_child_to(lhs, AST_node_t());
    }

    //'[...]'? '(...)'
    current = self_.ast_parse_opening(std::move(current), false);
    if (current.state == keyword_e::left_square_token) {
      self_.propagating_add_child_to(lhs, std::move(current));

      current = self_.pop_ahead();

      current = self_.ast_parse_opening(std::move(current), false);

    } else {
      self_.propagating_add_child_to(lhs, AST_node_t());
    }
    if (current.state == keyword_e::left_paren_token) {
      self_.propagating_add_child_to(lhs, std::move(current));

    } else {
      current = self_.error(std::move(current),
                            "  expected prameter list after fn id "_view);
    }

    //  ((':'|'=:')  very-tight-expr)?

    if (self_.ahead().state == keyword_e::colon_token ||
        self_.ahead().state == keyword_e::assign_colon_token) {
      auto ob = self_.ahead();
      self_.advance();

      {
        MJZ_UNUSED scope_switcher_t ss1_{self_.allow_ambigous_expr_expr, true};
        MJZ_UNUSED scope_switcher_t ss0_{self_.ambigous_expr_expr, false};
        AST_node_t ret_type_exp = self_.ast_parse(r_bp.very_tight(), true);

        if (!ret_type_exp) {
          self_.error(std::move(ob), "  expected return type after colon"_view);
        }
        self_.propagating_add_child_to(lhs, std::move(ret_type_exp));
      }

      if (self_.ahead().state == keyword_e::semicolon_token &&
          +(self_.ahead().family & operator_family_e::implicit_)) {
        self_.advance();
      }
    } else {
      self_.propagating_add_child_to(lhs, AST_node_t());
    }

    AST_node_t contract_spec{};
    // contract-spec?
    operator_family_e contract_mask_ =
        (operator_family_e::contracts | operator_family_e::prefix);
    while (contract_mask_ == (self_.ahead().family & contract_mask_)) {
      // maybe use direct call to handler?
      AST_node_t contract_op = self_.ast_parse(r_bp.very_tight(), true);
      if (!contract_op) {
        contract_op = self_.error(std::move(contract_op),
                                  "  expected contract spec colon"_view);
      }
      self_.propagating_add_child_to(lhs, std::move(contract_op));
    };
    self_.propagating_add_child_to(lhs, std::move(contract_spec));

    bool has_equals{};
    //('='? tighter-expr )?
    if (self_.ahead().state == keyword_e::assign_token) {
      self_.advance();
      has_equals = true;
    }
    AST_node_t body{AST_node_t()};
    if (self_.ahead().state != keyword_e::left_curly_token) {
      body = self_.ast_parse(r_bp.tighter_exprstmt(), true);

    } else {
      body = (self_.ahead());
      self_.advance();
      body = self_.ast_parse_opening(std::move(body), true);
    }
    if (has_equals && !body) {
      body = self_.error(std::move(body),
                         "  expected  body of function after  fn "_view);
    }

    self_.propagating_add_child_to(lhs, std::move(body));

    return lhs;
  }
};
template <>
struct keyword_spec_t<keyword_e::kw_if_token> : keyword_spec_base_t {
  MJZ_CX_FN AST_node_t
  ast_parse_exprstmt(scope_context_t &self_, AST_node_t &&lhs,
                     bind_powers_t bind_powers) const noexcept override {

    lhs.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;
    // "if" "(" expr ")" tighter-expr ("else" tighter-expr)?
    auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;

    AST_node_t expr = self_.ast_parse_opening_pop(false);

    if (expr.state != keyword_e::left_paren_token) {
      expr = self_.error(std::move(expr),
                         "  expected  opening paren '(' after if "_view);
    }
    AST_node_t blk = self_.ast_parse(r_bp.tighter_exprstmt(), true);
    if (!blk) {
      blk = self_.error(std::move(blk),
                        "  expected  expression after if (cond) "_view);
    }

    if (!self_.ahead() || self_.ahead().state != keyword_e::kw_else_token) {
      self_.propagating_add_child_to(lhs, std::move(expr), std::move(blk),
                                     AST_node_t());

      return lhs;
    }

    auto else_ = self_.pop_ahead();

    AST_node_t else_blk = self_.ast_parse(r_bp.tighter_exprstmt(), true);

    if (!else_blk) {
      else_ = self_.error(std::move(else_),
                          "   expected  expression after else "_view);
    }
    self_.propagating_add_child_to(lhs, std::move(expr), std::move(blk),
                                   std::move(else_blk));
    return lhs;
  }
};

template <>
struct keyword_spec_t<keyword_e::kw_while_token> : keyword_spec_base_t {
  MJZ_CX_FN AST_node_t
  ast_parse_exprstmt(scope_context_t &self_, AST_node_t &&lhs,
                     bind_powers_t bind_powers) const noexcept override {

    lhs.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;
    auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;
    AST_node_t expr = self_.ast_parse_opening_pop(false);

    if (expr.state != keyword_e::left_paren_token) {

      expr = self_.error(std::move(expr),
                         " expected  opening paren '(' after while"_view);
    }
    AST_node_t blk = self_.ast_parse(r_bp.tighter_exprstmt(), true);

    if (!blk) {
      blk = self_.error(std::move(blk),
                        " expected  expression after while (cond)"_view);
    }
    self_.propagating_add_child_to(lhs, std::move(expr), std::move(blk));

    return lhs;

    // "while" "(" expr ")"  tighter-expr
  }
};

template <>
struct keyword_spec_t<keyword_e::kw_do_token> : keyword_spec_base_t {
  MJZ_CX_FN AST_node_t
  ast_parse_exprstmt(scope_context_t &self_, AST_node_t &&lhs,
                     bind_powers_t bind_powers) const noexcept override {

    lhs.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;
    auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;
    AST_node_t blk = self_.ast_parse(r_bp.tighter_exprstmt(), true);

    if (!blk) {
      blk =
          self_.error(std::move(blk), "   expected  expression after do "_view);
    }

    auto while_ = self_.pop_ahead();
    if (!!while_ && while_.state == keyword_e::semicolon_token &&
        +(while_.family & operator_family_e::implicit_)) {
      while_ = self_.pop_ahead();
    }

    if (while_.state != keyword_e::kw_while_token) {

      while_ =
          self_.error(std::move(while_), "  expected  while after block"_view);
    }

    AST_node_t expr = self_.ast_parse_opening_pop(false);
    if (expr.state != keyword_e::left_paren_token) {
      expr = self_.error(std::move(expr),
                         "  expected  opening paren '(' after while "_view);
    }

    self_.propagating_add_child_to(lhs, std::move(expr), std::move(blk));

    return lhs;

    // "do"  tighter-expr "while" "(" cond ")"
  }
};

template <>
struct keyword_spec_t<keyword_e::kw_for_token> : keyword_spec_base_t {
  MJZ_CX_FN AST_node_t
  ast_parse_exprstmt(scope_context_t &self_, AST_node_t &&lhs,
                     bind_powers_t bind_powers) const noexcept override {

    lhs.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;
    auto &[lb_p, r_bp, min_bp, mid_bp] = bind_powers;
    auto paren = self_.ast_parse_opening_pop(false);

    if (paren.state != keyword_e::left_paren_token) {

      paren = self_.error(std::move(paren),
                          " expected  opening paren '(' after for  "_view);
    }

    AST_node_t blk = self_.ast_parse(r_bp.tighter_exprstmt(), true);

    if (!blk) {

      blk = self_.error(std::move(blk),
                        "  expected  expression after for (expr) "_view);
    }
    self_.propagating_add_child_to(lhs, std::move(paren), std::move(blk));
    return lhs;

    // for (...)  tighter-expr
  }
};

template <>
struct keyword_spec_t<keyword_e::kw_match_token> : keyword_spec_base_t {
  MJZ_CX_FN AST_node_t
  ast_parse_exprstmt(scope_context_t &self_, AST_node_t &&lhs,
                     bind_powers_t) const noexcept override {

    lhs.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;

    auto paren = self_.ast_parse_opening_pop(false);

    if (paren.state != keyword_e::left_paren_token) {

      paren = self_.error(std::move(paren),
                          " expected  opening paren '(' after match  "_view);
    }

    auto blk = self_.ast_parse_opening_pop(false);

    if (blk.state != keyword_e::left_curly_token) {

      blk = self_.error(std::move(blk),
                        "  expected  '{' after match (expr) "_view);
    }
    self_.propagating_add_child_to(lhs, std::move(paren), std::move(blk));
    return lhs;

    // match (...)  {...}
  }
};

template <>
struct keyword_spec_t<keyword_e::kw_switch_token> : keyword_spec_base_t {
  MJZ_CX_FN AST_node_t
  ast_parse_exprstmt(scope_context_t &self_, AST_node_t &&lhs,
                     bind_powers_t) const noexcept override {

    lhs.family &= freeze_fix_op_mask_v | operator_family_e::exprstmt;

    auto paren = self_.ast_parse_opening_pop(false);

    if (paren.state != keyword_e::left_paren_token) {

      paren = self_.error(std::move(paren),
                          " expected  opening paren '(' after switch  "_view);
    }

    auto blk = self_.ast_parse_opening_pop(false);

    if (blk.state != keyword_e::left_curly_token) {

      blk = self_.error(std::move(blk),
                        "  expected  '{' after switch (expr) "_view);
    }
    self_.propagating_add_child_to(lhs, std::move(paren), std::move(blk));
    return lhs;

    // switch (...)  {...}
  }
};

}; // namespace mcc::parser_ns

#endif // MJZ_MCC_SRC_PARSER_PRATT_SPECIAL_FILE_