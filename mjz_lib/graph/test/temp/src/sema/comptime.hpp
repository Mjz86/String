
#ifndef MJZ_MCC_SRC_SEMA_comptime_FILE_
#define MJZ_MCC_SRC_SEMA_comptime_FILE_
#include "scope.hpp"

namespace mcc::sema_ns {

// THE COMPTIME DRAFT ( the dcde111 ask : " a draft implementation of the
// turing complete sema " ) : the EVALUATION ENGINE that makes sema
// turing complete -- the tree-walking interpreter over the ` # ` calls ,
// with the memo + the cycle detection ( the undecidability handling ) .
//
// THE SHAPE ( the three pillars ) :
// - THE INTERPRETER ( ct_eval_t ) : the turing completeness itself -- a
//   call-driven tree walk over the AST ( the numerals , the binary ops ,
//   the if-expression , the calls , the recursion ) . the subset : the
//   ` = expr ` fn bodies ( the fact shape ) + the flat blocks ( the
//   last-expr reading ) , int64 values , the params as the environment .
//   honest gaps : no strings , no globals in bodies , int64 wrap .
// - THE MEMO ( the db in miniature ) : keyed by ( fn , the evaluated
//   args ) -- the SEMANTIC key ( fact ( 5 ) is fact ( 5 ) wherever it
//   appears ) . the tags : in_progress / fresh -- the same shape as
//   engine/database.hpp 's db_indexed_hash_t ( the production swap ) .
//   THE CYCLE RULE : re-entering an in_progress configuration IS the
//   nontermination detection -- ` fn loop ( n ) = loop ( n ) ; ` errors
//   , it never hangs .
// - THE DEPTH CAP ( the termination bound ) : the memo makes repeats
//   O ( 1 ) , the cap bounds the chain ( 512 ) -- a clean diagnostic ,
//   never a stack overflow .
//
// THE TEST STORY ( the " idk how i would test that " answer ) :
// - THE DIFFERENTIAL : the same expression computed BOTH ways -- the
//   interpreter at compile time ( sema.txt 's [ comptime ] line ) vs
//   gcc at RUNTIME ( the # passthrough : the cgen emits the call , cc
//   runs it , run.txt shows it ) . the two goldens live in ONE probe
//   folder -- a divergence ( the interpreter vs gcc semantics ) shows
//   as a golden pair that disagrees .
// - THE CYCLE PROBE : the deliberate infinite recursion must answer
//   the cyclic-dependency error ( err.txt golden ) + NO hang .
// - THE NESTING PROBE : # fact ( # fact ( 3 ) ) -- the inner eval feeds
//   the outer call , the report shows the value .
struct ct_value_t {
  int64_t i{};
};

// the source text of a node span ( the whole subtree : the call as
// written ) -- the report renders the call , the value shows the eval
MJZ_CX_FN str_t ct_src_of_span(parser_ns::scope_context_t &sc,
                               uintlen_t n_i) noexcept {
  struct w_t {
    parser_ns::scope_context_t &sc;
    const lexer_ns::token_t *first{};
    const lexer_ns::token_t *last{};
    uintlen_t depth{};
    MJZ_CX_FN void visit(uintlen_t n_i) noexcept {
      if (512u < ++depth) {
        --depth;
        return;
      }
      const parser_ns::AST_node_t &n = sc.node_areana[n_i];
      if (n.is_lexical() && n.token_index < sc.lex_tokens.size()) {
        const lexer_ns::token_t *t = &sc.lex_tokens[n.token_index];
        if (!first || t < first)
          first = t;
        if (!last || last < t)
          last = t;
      }
      for (uintlen_t kid : parser_ns::parse_output_base_t::children_ids_of(n))
        visit(sc.id_areana[kid]);
      --depth;
    }
  } w{sc};
  w.visit(n_i);
  if (!w.first || !w.last)
    return {};
  // the paired CLOSERS r not AST nodes ( the opening node carries the
  // pairing ) -- a call span ends at the closing paren : read the
  // tkn_pair off the root 's token
  const lexer_ns::token_t *end_t = w.last;
  if (sc.node_areana[n_i].state == lexer_ns::keyword_e::left_paren_token &&
      sc.node_areana[n_i].is_lexical()) {
    const lexer_ns::token_t &t = sc.lex_tokens[sc.node_areana[n_i].token_index];
    if (auto *pair = std::get_if<lexer_ns::token_t::tkn_pair>(&t.data))
      if (pair->corresponding < sc.lex_tokens.size())
        end_t = &sc.lex_tokens[pair->corresponding];
  }
  uintlen_t b = w.first->expr.line.content.i;
  uintlen_t e = end_t->expr.line.content.i + end_t->expr.line.content.n;
  return e <= b ? str_t{} : sc.file.content.make_substring(b, e - b);
}

struct ct_eval_t {
  parser_ns::scope_context_t &sc;
  // the memo : the SEMANTIC key ( the fn + the evaluated args ) -> the
  // tagged entry ( the db_indexed_hash_t shape in miniature )
  struct memo_entry_t {
    uinthash_t fn{};
    std::vector<int64_t> args{};
    enum class tag_e : uint8_t { in_progress_v, fresh_v };
    tag_e tag{tag_e::in_progress_v};
    ct_value_t val{};
  };
  std::vector<memo_entry_t> memo{};
  // the environment : the param bindings of the current invocation
  std::vector<pair_t<uinthash_t, int64_t>> env{};
  uintlen_t depth{};
  uintlen_t evaluated{}, errors{};

  static constexpr uintlen_t max_depth_v{512};

  MJZ_CX_FN const parser_ns::AST_node_t &node(uintlen_t i) const noexcept {
    return sc.node_areana[i];
  }
  MJZ_CX_FN str_t src_of(const parser_ns::AST_node_t &n) const noexcept {
    if (!n.is_lexical())
      return {};
    const lexer_ns::token_t &t = sc.lex_tokens[n.token_index];
    return sc.file.content.make_substring(t.expr.line.content.i,
                                          t.expr.line.content.n);
  }
  // the grouping paren unwrap ( ( expr ) : the 1-kid left_paren )
  MJZ_CX_FN uintlen_t group_payload(uintlen_t e_i) const noexcept {
    const parser_ns::AST_node_t &e = node(e_i);
    if (e.state == lexer_ns::keyword_e::left_paren_token) {
      auto kids = parser_ns::parse_output_base_t::children_ids_of(e);
      if (kids.size() == 1)
        return sc.id_areana[*kids.begin()];
    }
    return e_i;
  }
  MJZ_CX_FN void fail(uintlen_t n_i, str_t &&msg) noexcept {
    errors++;
    uintlen_t tok_i =
        node(n_i).is_lexical() ? node(n_i).token_index : uintlen_t(-1);
    lexer_ns::line_t line_{};
    if (tok_i != uintlen_t(-1) && tok_i < sc.lex_tokens.size())
      line_ = sc.lex_tokens[tok_i].expr.line;
    sc.errors.push_back(lexer_ns::merr_t{.err{std::move(msg)},
                                         .loc{.section = line_.content,
                                              .smallsec = line_.content,
                                              .line_index = line_.index,
                                              .line_count = line_.count,
                                              .file = sc.file}});
  }

  // the fn table : the scope-graph row for the name -> the origin node ->
  // the fn node ( its parent ) . the params r ALWAYS slot 5 , the body
  // is ALWAYS the last child ( the ` = expr ` short form + the full
  // form agree on both )
  MJZ_CX_FN uintlen_t find_fn(uintlen_t callee_i) const noexcept {
    uinthash_t h = parser_ns::identifier_hash_of_ast(sc, callee_i);
    for (uintlen_t scope_i{}; scope_i < sc.scope_node.size(); ++scope_i)
      for (const auto &row : sc.scope_node[scope_i].overload_sets)
        if (row.name == h) {
          uintlen_t origin =
              parser_ns::scope_node_t::decompose_taged(row.origin).first;
          uintlen_t fn_i = sc.node_parent[origin];
          if (fn_i != uintlen_t(-1) &&
              sc.node_areana[fn_i].state == lexer_ns::keyword_e::kw_fn_token)
            return fn_i;
        }
    return uintlen_t(-1);
  }

  // the param name walk ( the comma flattening + the a : t descent )
  MJZ_CX_FN void push_param(std::vector<uinthash_t> &params,
                            uintlen_t cur) const noexcept {
    for (uintlen_t d{}; d < 8 && cur != uintlen_t(-1); ++d) {
      const parser_ns::AST_node_t &cur_r = sc.node_areana[cur];
      if (cur_r.is_identifier()) {
        params.push_back(parser_ns::identifier_hash_of_ast(sc, cur));
        return;
      }
      if (!cur_r.is_lexical() || !cur_r.is_tree())
        return;
      auto kids = parser_ns::parse_output_base_t::children_ids_of(cur_r);
      if (!kids.size())
        return;
      cur = sc.id_areana[*kids.begin()];
    }
  }

  MJZ_CX_FN ct_value_t eval(uintlen_t n_i) noexcept;

  MJZ_CX_FN ct_value_t call_fn(uintlen_t callee_i,
                               const std::vector<int64_t> &args,
                               uintlen_t at_i) noexcept {
    // THE MEMO PROBE : fresh -> the value ; in_progress -> THE CYCLE (
    // the nontermination detection -- the configuration re-entered
    // itself , the answer is the error not the hang )
    uinthash_t h = parser_ns::identifier_hash_of_ast(sc, callee_i);
    for (const auto &e : memo)
      if (e.fn == h && e.args == args) {
        if (e.tag == memo_entry_t::tag_e::fresh_v)
          return e.val;
        fail(at_i, MCC_SAD_ERR("  cyclic comptime dependency ( the call "
                               "re-entered itself with the same arguments "
                               ") "));
        return {};
      }
    uintlen_t fn_i = find_fn(callee_i);
    if (fn_i == uintlen_t(-1)) {
      fail(at_i, MCC_SAD_ERR("  comptime callee is not a function "));
      return {};
    }
    if (max_depth_v <= ++depth) {
      --depth;
      fail(at_i, MCC_SAD_ERR("  comptime recursion too deep ( the "
                             "termination bound ) "));
      return {};
    }
    memo.push_back(memo_entry_t{h, args});
    uintlen_t memo_i = memo.size() - 1;
    uintlen_t err_before = errors;
    // the param names : slot 5 's statements
    auto fn_kids = parser_ns::parse_output_base_t::children_ids_of(node(fn_i));
    std::vector<uinthash_t> params{};
    if (6 < fn_kids.size()) {
      const parser_ns::AST_node_t &params_open =
          node(sc.id_areana[fn_kids.begin()[5]]);
      if (params_open.state == lexer_ns::keyword_e::left_paren_token)
        for (uintlen_t pid :
             parser_ns::parse_output_base_t::children_ids_of(params_open)) {
          uintlen_t stmt = sc.id_areana[pid];
          if (node(stmt).state == lexer_ns::keyword_e::comma_token) {
            for (uintlen_t cid :
                 parser_ns::parse_output_base_t::children_ids_of(node(stmt)))
              push_param(params, sc.id_areana[cid]);
          } else {
            push_param(params, stmt);
          }
        }
    }
    if (params.size() != args.size() || !args.size()) {
      if (params.size() != args.size())
        fail(at_i, MCC_SAD_ERR("  comptime call arity mismatch "));
      else
        fail(at_i, MCC_SAD_ERR("  comptime call needs arguments ( the "
                               "draft ) "));
      memo[memo_i].tag = memo_entry_t::tag_e::in_progress_v;
      // the errored entry must never memoize a bogus value : retire it
      memo.erase(memo.begin() + int64_t(memo_i));
      --depth;
      return {};
    }
    // the body : the LAST child
    uintlen_t body_i = sc.id_areana[fn_kids.end()[-1]];
    // the env swap ( the draft : the params + the literals only )
    std::vector<pair_t<uinthash_t, int64_t>> saved = std::move(env);
    env.clear();
    for (uintlen_t p{}; p < params.size(); ++p)
      env.push_back({params[p], args[p]});
    ct_value_t ret = eval(body_i);
    env = std::move(saved);
    // the errored call NEVER memoizes a bogus value : retire the entry (
    // a second # loop ( 1 ) re-errors honestly , it does not answer 0 )
    if (err_before < errors) {
      memo.erase(memo.begin() + int64_t(memo_i));
      --depth;
      return ret;
    }
    memo[memo_i].tag = memo_entry_t::tag_e::fresh_v;
    memo[memo_i].val = ret;
    --depth;
    evaluated++;
    return ret;
  }

  // the args of a call : the kids 1.. ( the comma flattening ) , each
  // EVALUATED ( the nesting : # fact ( # fact ( 3 ) ) -- the inner eval
  // feeds the outer )
  MJZ_CX_FN std::vector<int64_t>
  eval_args(const std::ranges::iota_view<mjz::uintlen_t, mjz::uintlen_t>
                &kids) noexcept {
    std::vector<int64_t> args{};
    for (uintlen_t ki = 1; ki < kids.size(); ++ki) {
      uintlen_t a_i = sc.id_areana[kids.begin()[ki]];
      if (node(a_i).state == lexer_ns::keyword_e::comma_token) {
        for (uintlen_t cid :
             parser_ns::parse_output_base_t::children_ids_of(node(a_i)))
          args.push_back(eval(sc.id_areana[cid]).i);
      } else {
        args.push_back(eval(a_i).i);
      }
    }
    return args;
  }
};

MJZ_CX_FN ct_value_t ct_eval_t::eval(uintlen_t n_i) noexcept {
  const parser_ns::AST_node_t &n = node(n_i);
  switch (n.state) {
  case lexer_ns::keyword_e::number_token: {
    auto opt = src_of(n).to_integral<int64_t>();
    if (!opt) {
      fail(n_i, MCC_SAD_ERR("  comptime numeral out of range "));
      return {};
    }
    return {*opt};
  }
  case lexer_ns::keyword_e::hash_token: {
    // the # node : the call rides as the single child ( the nested
    // comptime just evaluates -- the # IS the evaluation order )
    auto kids = parser_ns::parse_output_base_t::children_ids_of(n);
    if (kids.size())
      return eval(sc.id_areana[*kids.begin()]);
    return {};
  }
  case lexer_ns::keyword_e::identifier_token: {
    uinthash_t h = parser_ns::identifier_hash_of_ast(sc, n_i);
    for (const auto &b : env)
      if (get<0>(b) == h)
        return {get<1>(b)};
    fail(n_i, MCC_SAD_ERR("  unbound identifier at comptime "));
    return {};
  }
  default:
    break;
  }
  auto kids = parser_ns::parse_output_base_t::children_ids_of(n);
  switch (n.state) {
  case lexer_ns::keyword_e::add_token:
  case lexer_ns::keyword_e::sub_token:
  case lexer_ns::keyword_e::multiply_token:
  case lexer_ns::keyword_e::divide_token:
  case lexer_ns::keyword_e::modulus_token:
  case lexer_ns::keyword_e::less_than_token:
  case lexer_ns::keyword_e::greater_than_token:
  case lexer_ns::keyword_e::less_equal_token:
  case lexer_ns::keyword_e::greater_equal_token:
  case lexer_ns::keyword_e::equal_token:
  case lexer_ns::keyword_e::not_equal_token: {
    if (kids.size() < 2)
      break;
    int64_t l = eval(sc.id_areana[kids.begin()[0]]).i;
    int64_t r = eval(sc.id_areana[kids.begin()[1]]).i;
    switch (n.state) {
    case lexer_ns::keyword_e::add_token:
      return {l + r};
    case lexer_ns::keyword_e::sub_token:
      return {l - r};
    case lexer_ns::keyword_e::multiply_token:
      return {l * r};
    case lexer_ns::keyword_e::divide_token:
    case lexer_ns::keyword_e::modulus_token:
      if (!r) {
        fail(n_i, MCC_SAD_ERR("  comptime division by zero "));
        return {};
      }
      return n.state == lexer_ns::keyword_e::divide_token ? ct_value_t{l / r}
                                                          : ct_value_t{l % r};
    case lexer_ns::keyword_e::less_than_token:
      return {l < r};
    case lexer_ns::keyword_e::greater_than_token:
      return {l > r};
    case lexer_ns::keyword_e::less_equal_token:
      return {l <= r};
    case lexer_ns::keyword_e::greater_equal_token:
      return {l >= r};
    case lexer_ns::keyword_e::equal_token:
      return {l == r};
    default:
      return {l != r};
    }
  }
  case lexer_ns::keyword_e::kw_if_token: {
    // the if-expression : the cond ( the grouping unwrap ) , the then ,
    // the else -- the ternary shape
    if (kids.size() < 2)
      break;
    int64_t c = eval(group_payload(sc.id_areana[kids.begin()[0]])).i;
    if (c)
      return eval(sc.id_areana[kids.begin()[1]]);
    if (2 < kids.size())
      return eval(sc.id_areana[kids.begin()[2]]);
    return {};
  }
  case lexer_ns::keyword_e::left_paren_token: {
    if (kids.size() == 1)
      return eval(sc.id_areana[*kids.begin()]);
    if (kids.size()) {
      uintlen_t callee_i = sc.id_areana[*kids.begin()];
      if (node(callee_i).is_identifier())
        return call_fn(callee_i, eval_args(kids), n_i);
    }
    return {};
  }
  case lexer_ns::keyword_e::semicolon_token: {
    if (kids.size())
      return eval(sc.id_areana[*kids.begin()]);
    return {};
  }
  case lexer_ns::keyword_e::left_curly_token: {
    // the block body : the flat statements , the last expr = the value
    ct_value_t ret{};
    for (uintlen_t kid : kids)
      ret = eval(sc.id_areana[kid]);
    return ret;
  }
  default:
    break;
  }
  if (kids.size())
    return eval(sc.id_areana[*kids.begin()]);
  return {};
}

// THE COLLECTION : the # nodes of the tree ( the round 's worklist ) --
// the self-contained walk ( the fill is done , the tree is static )
struct ct_collect_t {
  parser_ns::scope_context_t &sc;
  std::vector<uintlen_t> hits{};
  uintlen_t depth{};
  MJZ_CX_FN void visit(uintlen_t n_i) noexcept {
    if (512u < ++depth) {
      --depth;
      return;
    }
    const parser_ns::AST_node_t &n = sc.node_areana[n_i];
    if (n.state == lexer_ns::keyword_e::hash_token)
      hits.push_back(n_i);
    for (uintlen_t kid : parser_ns::parse_output_base_t::children_ids_of(n))
      visit(sc.id_areana[kid]);
    --depth;
  }
};

// THE COMPTIME ROUND : the report section + the diagnostics . THE
// DIFFERENTIAL TEST : the sema.txt line vs the run.txt line ( the same
// expression , the interpreter vs gcc -- the probe folder 's golden pair )
MJZ_CX_FN str_t comptime_round(parser_ns::scope_context_t &sc) noexcept {
  ct_collect_t collect{sc};
  collect.visit(sc.node_areana.size() - 1);
  ct_eval_t ev{sc};
  str_t report{};
  for (uintlen_t n_i : collect.hits) {
    auto kids =
        parser_ns::parse_output_base_t::children_ids_of(sc.node_areana[n_i]);
    if (!kids.size())
      continue;
    uintlen_t call_i = sc.id_areana[*kids.begin()];
    uintlen_t err_before = ev.errors;
    ct_value_t v = ev.eval(call_i);
    str_t call_txt = ct_src_of_span(sc, call_i);
    if (err_before < ev.errors)
      formatln_to(report, "[comptime] {} : ERROR ( the err lane )"_fmt,
                  call_txt);
    else
      formatln_to(report, "[comptime] {} = {}"_fmt, call_txt, v.i);
  }
  formatln_to(report, "[comptime] {} calls : {} evaluated , {} errors"_fmt,
              collect.hits.size(), ev.evaluated, ev.errors);
  return report;
}

}; // namespace mcc::sema_ns

#endif // MJZ_MCC_SRC_SEMA_comptime_FILE_
