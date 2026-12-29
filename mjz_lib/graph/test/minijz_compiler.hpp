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
// minijz_compiler.hpp -- THE EQUATION-OPTIMIZING COMPILER ( the author 's
// ce338e0 ask : " make an equation optimizing compiler using
// ssa_linear_analysis and the other components , it should have a simple
// programing lang with th normal type of control flow , and input ( ) and
// print commands , u can see the minijzc , oe even extend it ? to make the
// mini compiler , the task is to give the optimized model of the
// expressions as a function " ) . the pipeline : the mini language (
// assigns , if / else , while , input ( ) , print ( ) ) parses to an AST ,
// the AST lowers to a CFG ( blocks + succ rows ) , the repo 's own kernels
// take it from there -- the dominators ( calculate_dominators_from_entry )
// , the dominance frontiers , the phi placement (
// calculate_phis_of_block ) -- and a Cytron-style dom-order rename walk
// builds the SSA def graph : every value is a def ( the input ( ) calls r
// the impure roots , the literals r consts , x = y is a copy , + and - r
// add words , * and neg r mult words , / and % r pure words , the merges r
// phi words ) . the def graph feeds
// def_linear_analysis_result_t :: make_oracle + make ( the standing
// criterion : eager == fixpoint ) and every print site gets its OPTIMIZED
// MODEL AS A FUNCTION : the structural word ( the class + the parameter ,
// the analysis 's own output ) + the exact symbolic polynomial when the
// closure admits one ( + , - , * over ONE input : the coeffs fall out ,
// degree capped ) -- the loop-carried + the branch-split values degrade to
// the honest general model . THE DIFFERENTIAL IS THE CRITERION : the
// interpreted program output must equal the model evaluated at the sample
// inputs , every print site , every sample . the driver : any TU includes
// this header and calls run_minijz_compiler_test ( ) ( returns 0 on pass )
// ; run_minijz_main ( argc , argv ) is the CLI face ( the program file ,
// the models report + the live interpret with stdin feeding input ( ) ) .
#ifndef MJZ_SRC_GRAPH_TEST_minijz_compiler_FILE_
#define MJZ_SRC_GRAPH_TEST_minijz_compiler_FILE_
#include "../../alllib_import.hpp"
#include "../ssa_linear_analysis.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns {
namespace minijz_ns {

using namespace mjz;
using namespace mjz::graph_ns;
inline static constexpr version_t version_v{};

// ------------------------------------------------------------------ the lexer

enum tok_e : uint8_t {
  tok_end,
  tok_num,
  tok_ident,
  tok_input,
  tok_print,
  tok_if,
  tok_else,
  tok_while,
  tok_lparen,
  tok_rparen,
  tok_lbrace,
  tok_rbrace,
  tok_semi,
  tok_assign,
  tok_plus,
  tok_minus,
  tok_star,
  tok_slash,
  tok_percent,
  tok_eq,
  tok_ne,
  tok_lt,
  tok_le,
  tok_gt,
  tok_ge,
  tok_andand,
  tok_oror,
  tok_bang,
};

struct lexer_t {
  std::string_view src{};
  uintlen_t pos{};
  int64_t num{};
  std::string_view name{};

  MJZ_CX_FN static bool is_digit(char c) noexcept {
    return '0' <= c && c <= '9';
  }
  MJZ_CX_FN static bool is_ident(char c) noexcept {
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || '_' == c;
  }

  tok_e next() noexcept {
    while (pos < src.size() && ' ' >= src[pos])
      ++pos; // any whitespace , newlines included
    if (pos >= src.size())
      return tok_end;
    const char c = src[pos];
    if (is_digit(c)) {
      uint64_t v = 0;
      while (pos < src.size() && is_digit(src[pos])) {
        v = v * 10 + uint64_t(src[pos] - '0');
        ++pos;
      }
      num = int64_t(v);
      return tok_num;
    }
    if (is_ident(c)) {
      const uintlen_t b = pos;
      while (pos < src.size() && is_ident(src[pos]))
        ++pos;
      name = src.substr(b, pos - b);
      if ("input" == name)
        return tok_input;
      if ("print" == name)
        return tok_print;
      if ("if" == name)
        return tok_if;
      if ("else" == name)
        return tok_else;
      if ("while" == name)
        return tok_while;
      return tok_ident;
    }
    ++pos;
    if ('=' == c)
      return src[pos] == '=' ? (++pos, tok_eq) : tok_assign;
    if ('!' == c)
      return src[pos] == '=' ? (++pos, tok_ne) : tok_bang;
    if ('<' == c)
      return src[pos] == '=' ? (++pos, tok_le) : tok_lt;
    if ('>' == c)
      return src[pos] == '=' ? (++pos, tok_ge) : tok_gt;
    if ('&' == c)
      return src[pos] == '&' ? (++pos, tok_andand) : tok_end;
    if ('|' == c)
      return src[pos] == '|' ? (++pos, tok_oror) : tok_end;
    if ('+' == c)
      return tok_plus;
    if ('-' == c)
      return tok_minus;
    if ('*' == c)
      return tok_star;
    if ('/' == c)
      return tok_slash;
    if ('%' == c)
      return tok_percent;
    if ('(' == c)
      return tok_lparen;
    if (')' == c)
      return tok_rparen;
    if ('{' == c)
      return tok_lbrace;
    if ('}' == c)
      return tok_rbrace;
    if (';' == c)
      return tok_semi;
    return tok_end;
  }
};

// ------------------------------------------------------------------ the AST

enum expr_k_e : uint8_t {
  ex_num,
  ex_var,
  ex_input,
  ex_add,
  ex_sub,
  ex_mul,
  ex_div,
  ex_mod,
  ex_neg,
  ex_not,
  ex_land,
  ex_lor,
  ex_lt,
  ex_le,
  ex_gt,
  ex_ge,
  ex_eq,
  ex_ne,
};

struct expr_t {
  expr_k_e kind{};
  int64_t num{};
  std::string_view name{};
  std::vector<expr_t> kids{};
};

struct stmt_t;
struct stmt_t {
  enum kind_e : uint8_t {
    st_assign,
    st_print,
    st_if,
    st_while,
    st_block
  } kind{};
  std::string_view var{};
  expr_t rhs{}; // the assign / print / if / while payload
  std::vector<stmt_t> body{};
  std::vector<stmt_t> else_body{};
};

// ------------------------------------------------------------------ the parser

struct parser_t {
  lexer_t lx{};
  tok_e cur{tok_end};
  bool bad{};

  void advance() noexcept { cur = lx.next(); }
  explicit parser_t(std::string_view src) noexcept : lx{src} { advance(); }

  expr_t parse_primary() noexcept {
    expr_t e{};
    if (tok_num == cur) {
      e.kind = ex_num;
      e.num = lx.num;
      advance();
      return e;
    }
    if (tok_input == cur) {
      e.kind = ex_input;
      advance();
      if (tok_lparen != cur)
        return (bad = true), e;
      advance();
      if (tok_rparen != cur)
        return (bad = true), e;
      advance();
      return e;
    }
    if (tok_ident == cur) {
      e.kind = ex_var;
      e.name = lx.name;
      advance();
      return e;
    }
    if (tok_lparen == cur) {
      advance();
      e = parse_expr();
      if (tok_rparen != cur)
        return (bad = true), e;
      advance();
      return e;
    }
    return (bad = true), e;
  }

  expr_t parse_unary() noexcept {
    if (tok_minus == cur) {
      advance();
      expr_t e{};
      e.kind = ex_neg;
      // the signed-literal fold : - 5 is ONE const def , not a neg of one
      if (tok_num == cur) {
        advance();
        e.kind = ex_num;
        e.num = -lx.num;
        return e;
      }
      e.kids.push_back(parse_unary());
      return e;
    }
    if (tok_plus == cur) {
      advance();
      return parse_unary();
    }
    if (tok_bang == cur) {
      advance();
      expr_t e{};
      e.kind = ex_not;
      e.kids.push_back(parse_unary());
      return e;
    }
    return parse_primary();
  }

  expr_t parse_mul() noexcept {
    expr_t e = parse_unary();
    while (tok_star == cur || tok_slash == cur || tok_percent == cur) {
      const tok_e op = cur;
      advance();
      expr_t r = parse_unary();
      expr_t top{};
      top.kind = tok_star == op ? ex_mul : tok_slash == op ? ex_div : ex_mod;
      top.kids.push_back(e);
      top.kids.push_back(r);
      e = top;
    }
    return e;
  }

  expr_t parse_add() noexcept {
    expr_t e = parse_mul();
    while (tok_plus == cur || tok_minus == cur) {
      const tok_e op = cur;
      advance();
      expr_t r = parse_mul();
      expr_t top{};
      top.kind = tok_plus == op ? ex_add : ex_sub;
      top.kids.push_back(e);
      top.kids.push_back(r);
      e = top;
    }
    return e;
  }

  expr_t parse_cmp() noexcept {
    expr_t e = parse_add();
    if (tok_lt == cur || tok_le == cur || tok_gt == cur || tok_ge == cur ||
        tok_eq == cur || tok_ne == cur) {
      const tok_e op = cur;
      advance();
      expr_t r = parse_add();
      expr_t top{};
      top.kind = tok_lt == op   ? ex_lt
                 : tok_le == op ? ex_le
                 : tok_gt == op ? ex_gt
                 : tok_ge == op ? ex_ge
                 : tok_eq == op ? ex_eq
                                : ex_ne;
      top.kids.push_back(e);
      top.kids.push_back(r);
      return top;
    }
    return e;
  }

  expr_t parse_and() noexcept {
    expr_t e = parse_cmp();
    while (tok_andand == cur) {
      advance();
      expr_t r = parse_cmp();
      expr_t top{};
      top.kind = ex_land;
      top.kids.push_back(e);
      top.kids.push_back(r);
      e = top;
    }
    return e;
  }

  expr_t parse_expr() noexcept {
    expr_t e = parse_and();
    while (tok_oror == cur) {
      advance();
      expr_t r = parse_and();
      expr_t top{};
      top.kind = ex_lor;
      top.kids.push_back(e);
      top.kids.push_back(r);
      e = top;
    }
    return e;
  }

  stmt_t parse_stmt();

  std::vector<stmt_t> parse_block_body() noexcept {
    std::vector<stmt_t> out{};
    while (tok_rbrace != cur && tok_end != cur)
      if (stmt_t s = parse_stmt(); !bad)
        out.push_back(std::move(s));
      else
        break;
    return out;
  }
};

inline stmt_t parser_t::parse_stmt() {
  stmt_t s{};
  if (tok_lbrace == cur) {
    advance();
    s.kind = stmt_t::st_block;
    s.body = parse_block_body();
    if (tok_rbrace != cur)
      bad = true;
    else
      advance();
    return s;
  }
  if (tok_if == cur) {
    advance();
    if (tok_lparen != cur)
      return (bad = true), s;
    advance();
    s.kind = stmt_t::st_if;
    s.rhs = parse_expr();
    if (tok_rparen != cur)
      return (bad = true), s;
    advance();
    s.body.push_back(parse_stmt());
    if (bad)
      return s;
    if (tok_else == cur) {
      advance();
      s.else_body.push_back(parse_stmt());
    }
    return s;
  }
  if (tok_while == cur) {
    advance();
    if (tok_lparen != cur)
      return (bad = true), s;
    advance();
    s.kind = stmt_t::st_while;
    s.rhs = parse_expr();
    if (tok_rparen != cur)
      return (bad = true), s;
    advance();
    s.body.push_back(parse_stmt());
    return s;
  }
  if (tok_print == cur) {
    advance();
    if (tok_lparen != cur)
      return (bad = true), s;
    advance();
    s.kind = stmt_t::st_print;
    s.rhs = parse_expr();
    if (tok_rparen != cur)
      return (bad = true), s;
    advance();
    if (tok_semi != cur)
      return (bad = true), s;
    advance();
    return s;
  }
  if (tok_ident == cur) {
    s.kind = stmt_t::st_assign;
    s.var = lx.name;
    advance();
    if (tok_assign != cur)
      return (bad = true), s;
    advance();
    s.rhs = parse_expr();
    if (tok_semi != cur)
      return (bad = true), s;
    advance();
    return s;
  }
  return (bad = true), s;
}

inline std::vector<stmt_t> parse_program(std::string_view src,
                                         bool &bad) noexcept {
  parser_t p{src};
  std::vector<stmt_t> out{};
  bad = false;
  while (tok_end != p.cur)
    if (stmt_t s = p.parse_stmt(); !p.bad)
      out.push_back(std::move(s));
    else
      break;
  bad = p.bad || tok_end != p.cur;
  return out;
}

// ------------------------------------------------------------- the CFG + defs
// the block ops : assigns ( var = rhs ) , prints ( print ( rhs ) ) and the
// conds ( the if / while gates -- succ [ 0 ] is the TRUE side , succ [ 1 ]
// the FALSE side , a single succ otherwise ) .

enum op_k_e : uint8_t { op_assign, op_print, op_cond };

struct op_t {
  op_k_e kind{};
  uintlen_t var{}; // the assign target ( the interned var id )
  expr_t rhs{};
};

struct block_t {
  std::vector<op_t> ops{};
  std::vector<uintlen_t> succ{};
};

struct def_rec_t {
  // the seed word : impure for input ( ) , const for the literals , copy
  // for x = y , add for + / - , mult for * and neg , pure for / % and the
  // boolean family , phi for the merges .
  enum eval_k_e : uint8_t {
    ev_const,
    ev_input,
    ev_copy,
    ev_add,
    ev_sub,
    ev_mul,
    ev_div,
    ev_mod,
    ev_neg,
    ev_phi,
    ev_bool,
  } eval{};
  int64_t num{};
  uintlen_t var{};
  uintlen_t ordinal{}; // the print / input ordinal ( the report 's names )
  uintlen_t block{};   // the creation block ( the optz emitter 's temp home )
  expr_k_e boole{};    // the boolean sub-kind ( ev_bool defs -- the fold +
                       // the rebuild read it back )
  std::vector<uintlen_t> args{};
};

struct program_t {
  std::string_view src{};
  std::vector<block_t> blocks{};
  std::vector<std::string> var_names{};
  uintlen_t var_of(std::string_view name) noexcept {
    for (uintlen_t i = 0; i < var_names.size(); ++i)
      if (var_names[i] == name)
        return i;
    var_names.emplace_back(name);
    return uintlen_t(var_names.size() - 1);
  }
  uintlen_t find_var(std::string_view name) const noexcept {
    for (uintlen_t i = 0; i < var_names.size(); ++i)
      if (var_names[i] == name)
        return i;
    return uintlen_t(0); // unreachable ( the lowering interned them all )
  }
};

// the CFG builder : the AST walk splits the statement list into blocks ,
// the if / while shapes own their sub-blocks , every block ends with its
// succ edges .

struct cfg_builder_t {
  program_t *pg{};
  uintlen_t make_block() noexcept {
    pg->blocks.emplace_back();
    return uintlen_t(pg->blocks.size() - 1);
  }

  // every var name interns AT THE LOWERING ( the walk then only looks up
  // -- the assign targets + every read in every rhs ) .
  void intern_expr(const expr_t &e) noexcept {
    if (ex_var == e.kind)
      (void)pg->var_of(e.name);
    for (const expr_t &k : e.kids)
      intern_expr(k);
  }

  void lower(const std::vector<stmt_t> &body, uintlen_t cur,
             uintlen_t exit) noexcept {
    for (const stmt_t &s : body)
      cur = lower_one(s, cur, exit);
    if (cur != exit)
      pg->blocks[cur].succ.push_back(exit);
  }

  uintlen_t lower_one(const stmt_t &s, uintlen_t cur, uintlen_t exit) noexcept {
    switch (s.kind) {
    case stmt_t::st_block: {
      lower(s.body, cur, exit);
      return exit;
    }
    case stmt_t::st_assign: {
      intern_expr(s.rhs);
      op_t op{op_assign, pg->var_of(s.var), s.rhs};
      pg->blocks[cur].ops.push_back(std::move(op));
      return cur;
    }
    case stmt_t::st_print: {
      intern_expr(s.rhs);
      op_t op{op_print, uintlen_t(-1), s.rhs};
      pg->blocks[cur].ops.push_back(std::move(op));
      return cur;
    }
    case stmt_t::st_if: {
      intern_expr(s.rhs);
      const uintlen_t join = make_block();
      uintlen_t then_b = make_block();
      uintlen_t else_b = join;
      if (!s.else_body.empty())
        else_b = make_block();
      op_t op{op_cond, uintlen_t(-1), s.rhs};
      pg->blocks[cur].ops.push_back(std::move(op));
      pg->blocks[cur].succ.push_back(then_b);
      pg->blocks[cur].succ.push_back(else_b);
      lower(s.body, then_b, join);
      if (!s.else_body.empty())
        lower(s.else_body, else_b, join);
      return join;
    }
    case stmt_t::st_while: {
      intern_expr(s.rhs);
      const uintlen_t header = make_block();
      pg->blocks[cur].succ.push_back(header);
      const uintlen_t body_b = make_block();
      const uintlen_t after = make_block();
      op_t op{op_cond, uintlen_t(-1), s.rhs};
      pg->blocks[header].ops.push_back(std::move(op));
      pg->blocks[header].succ.push_back(body_b);
      pg->blocks[header].succ.push_back(after);
      lower(s.body, body_b, header);
      return after;
    }
    }
    return cur;
  }
};

inline program_t lower_program(const std::vector<stmt_t> &body,
                               std::string_view src) noexcept {
  program_t pg{};
  pg.src = src;
  cfg_builder_t b{&pg};
  const uintlen_t entry = b.make_block();
  const uintlen_t exit = b.make_block();
  b.lower(body, entry, exit);
  return pg;
}

// ------------------------------------------------- the SSA def-graph builder
// the dom-order rename walk : the current def per var rides a stack , the
// phi defs come pre-made at the block entry ( the repo 's phi placement )
// and every pred fills the phi args from its own current defs at exit .

using la_draft_t = def_linear_analysis_result_t<version_v>;
using la_def_t = la_draft_t::def_t;

struct def_graph_t {
  std::vector<def_rec_t> defs{};
  std::vector<std::vector<uintlen_t>> rows{}; // def -> args ( the forest )
  std::vector<la_def_t> seeds{};
  // the print sites : ( block , def , the source var name when known )
  struct site_t {
    uintlen_t block{};
    uintlen_t def{};
    std::string_view var{};
  };
  std::vector<site_t> sites{};
  // the cond sites + the assign sites ( the optz round 's additions : the
  // DCE roots + the op zip -- pushed in visit order , the per-block runs
  // contiguous ) .
  std::vector<site_t> cond_sites{};
  std::vector<site_t> assign_sites{};
  uintlen_t input_count{};
};

struct ssa_walk_t {
  const program_t *pg{};
  def_graph_t *dg{};
  std::vector<uintlen_t> idoms{};
  std::vector<std::vector<uintlen_t>> dom_children{};
  traversal_result_t<version_v> succs{};
  traversal_result_t<version_v> preds{};
  traversal_result_t<version_v> phis_of_block{};
  std::vector<uintlen_t> current{};          // var -> def
  std::vector<std::vector<uintlen_t>> stack; // var -> def stack
  std::vector<uintlen_t> phi_def_of{};       // ( block , var ) -> def
  std::vector<uintlen_t> block_popped{};
  uintlen_t cur_block{}; // the stamp : every new_def records its home block

  uintlen_t find_var(std::string_view name) const noexcept {
    for (uintlen_t i = 0; i < pg->var_names.size(); ++i)
      if (pg->var_names[i] == name)
        return i;
    return uintlen_t(0); // unreachable ( the lowering interned them all )
  }

  uintlen_t new_def(def_rec_t rec) noexcept {
    rec.block = cur_block;
    dg->defs.push_back(std::move(rec));
    dg->rows.emplace_back();
    dg->seeds.push_back(la_def_t::make_impure());
    return uintlen_t(dg->defs.size() - 1);
  }

  uintlen_t eval(const expr_t &e) noexcept {
    switch (e.kind) {
    case ex_num: {
      def_rec_t r{};
      r.eval = def_rec_t::ev_const;
      r.num = e.num;
      const uintlen_t d = new_def(r);
      dg->seeds[d] = e.num < 0 ? la_def_t::make_const(uintlen_t(-e.num) + 1)
                               : la_def_t::make_const(uintlen_t(e.num) + 1);
      return d;
    }
    case ex_input: {
      def_rec_t r{};
      r.eval = def_rec_t::ev_input;
      r.ordinal = dg->input_count++;
      const uintlen_t d = new_def(r);
      dg->seeds[d] = la_def_t::make_impure();
      return d;
    }
    case ex_var:
      return current[find_var(e.name)];
    case ex_add:
    case ex_sub: {
      const uintlen_t a = eval(e.kids[0]);
      const uintlen_t b = eval(e.kids[1]);
      def_rec_t r{};
      r.eval = ex_add == e.kind ? def_rec_t::ev_add : def_rec_t::ev_sub;
      r.args = {a, b};
      const uintlen_t d = new_def(r);
      dg->seeds[d] = la_def_t::make_args_only_added();
      dg->rows[d] = {a, b};
      return d;
    }
    case ex_mul: {
      const uintlen_t a = eval(e.kids[0]);
      const uintlen_t b = eval(e.kids[1]);
      def_rec_t r{};
      r.eval = def_rec_t::ev_mul;
      r.args = {a, b};
      const uintlen_t d = new_def(r);
      dg->seeds[d] = la_def_t::make_args_mult_by_consts();
      dg->rows[d] = {a, b};
      return d;
    }
    case ex_neg: {
      const uintlen_t a = eval(e.kids[0]);
      def_rec_t r{};
      r.eval = def_rec_t::ev_neg;
      r.args = {a};
      const uintlen_t d = new_def(r);
      dg->seeds[d] = la_def_t::make_args_mult_by_consts();
      dg->rows[d] = {a};
      return d;
    }
    case ex_div:
    case ex_mod: {
      const uintlen_t a = eval(e.kids[0]);
      const uintlen_t b = eval(e.kids[1]);
      def_rec_t r{};
      r.eval = ex_div == e.kind ? def_rec_t::ev_div : def_rec_t::ev_mod;
      r.args = {a, b};
      const uintlen_t d = new_def(r);
      dg->seeds[d] = la_def_t::make_general_pure_function();
      dg->rows[d] = {a, b};
      return d;
    }
    default: { // the boolean family ( the conds ) : the pure words
      std::vector<uintlen_t> args{};
      for (const expr_t &k : e.kids)
        args.push_back(eval(k));
      def_rec_t r{};
      r.eval = def_rec_t::ev_bool;
      r.boole = e.kind;
      r.args = args;
      const uintlen_t d = new_def(r);
      dg->seeds[d] = la_def_t::make_general_pure_function();
      dg->rows[d] = args;
      return d;
    }
    }
  }

  // the copy seat : x = y with y a bare var read is the copy word , its
  // arg + the seed target = the source def .
  uintlen_t eval_assign_rhs(const expr_t &e) noexcept {
    if (ex_var == e.kind) {
      const uintlen_t a = current[find_var(e.name)];
      def_rec_t r{};
      r.eval = def_rec_t::ev_copy;
      r.args = {a};
      const uintlen_t d = new_def(r);
      dg->seeds[d] = la_def_t::make_value_alias(a);
      dg->rows[d] = {a};
      return d;
    }
    return eval(e);
  }

  void visit(uintlen_t b) noexcept {
    cur_block = b;
    std::vector<uintlen_t> pushed{};
    for (uintlen_t v : phis_of_block.get_row_of(b)) {
      const uintlen_t d = phi_def_of[b * pg->var_names.size() + v];
      stack[v].push_back(d);
      current[v] = d;
      pushed.push_back(v);
    }
    for (const op_t &op : pg->blocks[b].ops) {
      if (op_assign == op.kind) {
        // the assign pushes TOO ( the Cytron stack : a branch-local def
        // never leaks into a sibling branch -- the restore pops at the
        // block exit ) .
        const uintlen_t d = eval_assign_rhs(op.rhs);
        dg->assign_sites.push_back({b, d, pg->var_names[op.var]});
        stack[op.var].push_back(d);
        current[op.var] = d;
        pushed.push_back(op.var);
      } else if (op_print == op.kind) {
        const uintlen_t d = eval(op.rhs);
        dg->sites.push_back({b, d, ""});
      } else {
        const uintlen_t d = eval(op.rhs); // the cond def ( its own pure word )
        dg->cond_sites.push_back({b, d, ""});
      }
    }
    for (uintlen_t s_i = 0; s_i < pg->blocks[b].succ.size(); ++s_i) {
      const uintlen_t s = pg->blocks[b].succ[s_i];
      // the pred slot : THIS block 's index in the succ 's pred row
      uintlen_t slot = uintlen_t(-1);
      const auto prow = preds.get_row_of(s);
      uintlen_t p_i = 0;
      for (const uintlen_t cand : prow) {
        if (cand == b)
          slot = p_i;
        ++p_i;
      }
      for (uintlen_t v : phis_of_block.get_row_of(s)) {
        const uintlen_t phi = phi_def_of[s * pg->var_names.size() + v];
        if (uintlen_t(-1) != slot)
          dg->defs[phi].args[slot] = current[v];
      }
    }
    for (uintlen_t c : dom_children[b])
      visit(c);
    for (uintlen_t v : pushed) {
      stack[v].pop_back();
      current[v] = stack[v].empty() ? uintlen_t(0) : stack[v].back();
    }
  }
};

inline def_graph_t build_def_graph(program_t &pg, bool &ok) noexcept {
  def_graph_t dg{};
  ok = true;
  const uintlen_t nb = uintlen_t(pg.blocks.size());
  std::vector<std::vector<uintlen_t>> succ_rows(nb);
  for (uintlen_t b = 0; b < nb; ++b)
    succ_rows[b] = pg.blocks[b].succ;
  ssa_walk_t w{};
  w.pg = &pg;
  w.dg = &dg;
  w.succs = make_basic_forest<version_v>(succ_rows);
  w.preds = w.succs.make_inv();
  w.idoms = calculate_dominators_from_entry<version_v>(0, w.succs, w.preds);
  const auto frontiers =
      calculate_dominance_frontiers_given_dominators<version_v>(w.idoms,
                                                                w.preds);
  // the write blocks per var ( the phi placement 's input )
  const uintlen_t nv = uintlen_t(pg.var_names.size());
  std::vector<std::vector<uintlen_t>> writes(nv);
  for (uintlen_t b = 0; b < nb; ++b)
    for (const op_t &op : pg.blocks[b].ops)
      if (op_assign == op.kind)
        writes[op.var].push_back(b);
  const auto writes_forest = make_basic_forest<version_v>(writes);
  w.phis_of_block = calculate_phis_of_block<version_v>(
      frontiers, writes_forest,
      make_edgeless_view_of<version_v>(writes_forest));
  w.dom_children.assign(nb, {});
  for (uintlen_t b = 0; b < nb; ++b) {
    if (uintlen_t(-1) == w.idoms[b] || b == w.idoms[b])
      continue;
    w.dom_children[w.idoms[b]].push_back(b);
  }
  w.current.assign(nv, 0);
  w.stack.assign(nv, std::vector<uintlen_t>{});
  w.phi_def_of.assign(nb * nv, uintlen_t(-1));
  // the implicit def 0 : every var 's uninit value ( the zero the reads-
  // before-defs fall back on -- the honest uninit word , its dependence
  // never pollutes : the unreducible barrier ) .
  {
    def_rec_t r{};
    r.eval = def_rec_t::ev_const;
    r.num = 0;
    r.var = uintlen_t(-1);
    dg.defs.push_back(r);
    dg.rows.emplace_back();
    dg.seeds.push_back(la_def_t::make_uninitialized());
  }
  // the phi defs PRE-MADE ( the repo 's phi placement drives the ids ) --
  // every pred fills its arg slot at its own exit , whichever walk order
  // the dom children ride . the home stamp : new_def stamps cur_block , so
  // the pre-pass rides b itself ( the phi 's ( args , pred ) semantics --
  // the arg slot per pred = the var 's reaching value at that pred 's exit
  // -- the emitter 's phi temp captures the var at the home 's head ) .
  for (uintlen_t b = 0; b < nb; ++b) {
    w.cur_block = b;
    for (uintlen_t v : w.phis_of_block.get_row_of(b)) {
      def_rec_t r{};
      r.eval = def_rec_t::ev_phi;
      r.var = v;
      r.block = b; // the phi 's home block ( the emitter 's var leaf )
      r.args.assign(w.preds.get_row_of(b).size(), uintlen_t(-1));
      const uintlen_t phi = w.new_def(r);
      dg.seeds[phi] = la_def_t::make_select_merge();
      w.phi_def_of[b * nv + v] = phi;
    }
  }
  w.visit(0);
  // the rows for the analysis : every def 's filled args ( a hole = an
  // unfilled phi arg -- impossible on a fully-reachable CFG , guarded )
  for (uintlen_t d = 0; d < dg.defs.size(); ++d) {
    if (def_rec_t::ev_phi == dg.defs[d].eval) {
      for (uintlen_t a : dg.defs[d].args)
        if (uintlen_t(-1) == a)
          ok = false;
      dg.rows[d] = dg.defs[d].args;
    }
  }
  // the site var names ( the report 's face ) : the print 's def walks to
  // its var when the print is exactly a var read -- cosmetic only .
  return dg;
}

// ------------------------------------------------ the analysis + the models
// THE OPTIMIZED MODEL AS A FUNCTION : the word ( the structural class ,
// the parameter ) comes from the analysis itself ; the exact polynomial
// comes from the symbolic walk over the same def DAG ( + , - , * over ONE
// input -- the coeffs fall out ) . the loop-carried + the branch-split
// values degrade to the honest general model . the differential is the
// criterion : the interpreted output == the model at the sample inputs .

struct model_t {
  bool general{true};
  std::vector<int64_t> poly{};    // the coeffs , low -> high
  uintlen_t param{uintlen_t(-1)}; // the input def id ( the parameter )
  const char *why{"general"};     // the degradation reason ( the report )
};

struct analysis_t {
  const program_t *pg{};
  const def_graph_t *dg{};
  la_draft_t eager{};
  la_draft_t fixpoint{};
  bool faces_agree{true};

  const la_def_t &word(uintlen_t d) const noexcept {
    return eager.analysis_of_def[d];
  }

  // THE COMPOSED WORD ( the taxonomy seat , the author 's 024b535
  // statement ) : the class of the def in its ROOT parameter -- the join of
  // the own class down the target chain ( add over mult = ADD_MUL , the
  // linear transformation ; anything over poly = POLY , the polynomial ) .
  // the layered words stay the analysis 's own ( the target 's class never
  // rides the dependent 's op -- the 7dd2a10 oracle ) ; the composition
  // flattens them for the report . the terminal families keep their own
  // words .
  struct composed_t {
    la_def_t::op_flag_e op{};
    uintlen_t root{uintlen_t(-1)};
  };
  composed_t composed(uintlen_t d) const noexcept {
    const la_def_t w = word(d);
    if (w.is_impure())
      return {w.op(), d};
    if (w.is_constlike() || w.is_uninitialized() || !w.has_target())
      return {w.op(), d};
    const composed_t inner = composed(w.target());
    return {la_def_t::join_op(w.op(), inner.op), inner.root};
  }
};

// the symbolic walk : white / gray / black ( a gray hit = the loop-carried
// cycle -- the general word ) . the phi : all the non-self args must agree
// on the SAME polynomial ( the equal-branch join survives , the branch
// split degrades ) . the degree cap + the coeff guard keep the int64 world
// honest .
struct symbolic_t {
  const def_graph_t *dg{};
  std::vector<model_t> memo{};
  std::vector<uint8_t> color{}; // 0 white 1 gray 2 black

  static constexpr uintlen_t degree_cap = 8;
  static constexpr int64_t coeff_guard = int64_t(1) << 40;

  model_t poly_of(int64_t c) const noexcept {
    return {false, {c}, uintlen_t(-1), "const"};
  }

  static bool same_poly(const model_t &a, const model_t &b) noexcept {
    return !a.general && !b.general && a.param == b.param && a.poly == b.poly;
  }

  model_t eval(uintlen_t d) noexcept {
    if (2 == color[d])
      return memo[d];
    if (1 == color[d])
      return {true, {}, uintlen_t(-1), "the loop-carried cycle"};
    color[d] = 1;
    model_t out = eval_impl(d);
    color[d] = 2;
    memo[d] = out;
    return out;
  }

  model_t join_arg(model_t acc, const model_t &a) noexcept {
    if (acc.general && a.general)
      return acc;
    if (acc.general || a.general)
      return {true, {}, uintlen_t(-1), acc.general ? acc.why : a.why};
    if (same_poly(acc, a))
      return acc;
    return {true, {}, uintlen_t(-1), "the branch split"};
  }

  model_t eval_impl(uintlen_t d) noexcept {
    const def_rec_t &r = dg->defs[d];
    switch (r.eval) {
    case def_rec_t::ev_const:
      return poly_of(r.num);
    case def_rec_t::ev_input: {
      model_t m{false, {0, 1}, d, "the parameter"};
      return m;
    }
    case def_rec_t::ev_copy:
      return eval(r.args[0]);
    case def_rec_t::ev_add:
    case def_rec_t::ev_sub: {
      model_t a = eval(r.args[0]);
      model_t b = eval(r.args[1]);
      if (a.general || b.general)
        return {true, {}, uintlen_t(-1), a.general ? a.why : b.why};
      const int64_t sgn = def_rec_t::ev_add == r.eval ? 1 : -1;
      if (a.param != b.param && a.param != uintlen_t(-1) &&
          b.param != uintlen_t(-1))
        return {true, {}, uintlen_t(-1), "the multi-parameter mix"};
      const uintlen_t param = a.param == uintlen_t(-1) ? b.param : a.param;
      std::vector<int64_t> c{a.poly};
      c.resize(std::max(a.poly.size(), b.poly.size()), 0);
      for (uintlen_t i = 0; i < b.poly.size(); ++i)
        c[i] += sgn * b.poly[i];
      for (int64_t v : c)
        if (v > coeff_guard || v < -coeff_guard)
          return {true, {}, uintlen_t(-1), "the coeff guard"};
      return {false, std::move(c), param, "poly"};
    }
    case def_rec_t::ev_mul: {
      model_t a = eval(r.args[0]);
      model_t b = eval(r.args[1]);
      if (a.general || b.general)
        return {true, {}, uintlen_t(-1), a.general ? a.why : b.why};
      if (a.param != b.param && a.param != uintlen_t(-1) &&
          b.param != uintlen_t(-1))
        return {true, {}, uintlen_t(-1), "the multi-parameter mix"};
      const uintlen_t param = a.param == uintlen_t(-1) ? b.param : a.param;
      const std::vector<int64_t> &A = a.poly;
      const std::vector<int64_t> &B = b.poly;
      if (A.size() + B.size() - 2 > degree_cap)
        return {true, {}, uintlen_t(-1), "the degree cap"};
      std::vector<int64_t> c(A.size() + B.size() - 1, 0);
      for (uintlen_t i = 0; i < A.size(); ++i)
        for (uintlen_t j = 0; j < B.size(); ++j)
          c[i + j] += A[i] * B[j];
      for (int64_t v : c)
        if (v > coeff_guard || v < -coeff_guard)
          return {true, {}, uintlen_t(-1), "the coeff guard"};
      return {false, std::move(c), param, "poly"};
    }
    case def_rec_t::ev_neg: {
      model_t a = eval(r.args[0]);
      if (a.general)
        return a;
      std::vector<int64_t> c{a.poly};
      for (int64_t &v : c)
        v = -v;
      return {false, std::move(c), a.param, "poly"};
    }
    case def_rec_t::ev_phi: {
      // the self args ( the back edge ) skip : the trivial phi survives ,
      // the loop-carried arg degrades through the gray hit , the branch
      // split degrades through the join .
      model_t acc{false, {}, uintlen_t(-1), "phi"};
      bool first = true;
      for (uintlen_t a : r.args) {
        if (a == d)
          continue;
        const model_t m = eval(a);
        if (first) {
          acc = m;
          first = false;
        } else {
          acc = join_arg(acc, m);
        }
      }
      if (first)
        return {true, {}, uintlen_t(-1), "the empty phi"};
      return acc;
    }
    default: // ev_div , ev_mod , ev_bool : the honest general family
      return {true,
              {},
              uintlen_t(-1),
              def_rec_t::ev_div == r.eval || def_rec_t::ev_mod == r.eval
                  ? "the division family"
                  : "the boolean family"};
    }
  }
};

// ----------------------------------------------------------- the interpreter

struct interp_t {
  const program_t *pg{};
  std::vector<int64_t> env{};
  const std::vector<int64_t> *inputs{};
  uintlen_t input_cursor{};
  std::vector<std::pair<uintlen_t, int64_t>> prints{}; // ( site , value )
  uint64_t steps{};

  int64_t eval(const expr_t &e) noexcept {
    ++steps;
    if (steps > 100000)
      return 0;
    switch (e.kind) {
    case ex_num:
      return e.num;
    case ex_var:
      return env[pg->find_var(e.name)];
    case ex_input:
      return input_cursor < inputs->size() ? (*inputs)[input_cursor++] : 0;
    case ex_add:
      return eval(e.kids[0]) + eval(e.kids[1]);
    case ex_sub:
      return eval(e.kids[0]) - eval(e.kids[1]);
    case ex_mul:
      return eval(e.kids[0]) * eval(e.kids[1]);
    case ex_div: {
      // both operands always eval : the input ( ) side effect ( the
      // consumption order ) must fire even under the zero guard -- a
      // short-circuited left operand desyncs the cursor from the static
      // ordinals
      const int64_t a = eval(e.kids[0]);
      const int64_t b = eval(e.kids[1]);
      return b ? a / b : 0;
    }
    case ex_mod: {
      const int64_t a = eval(e.kids[0]);
      const int64_t b = eval(e.kids[1]);
      return b ? a % b : 0;
    }
    case ex_neg:
      return -eval(e.kids[0]);
    case ex_not:
      return !eval(e.kids[0]);
    case ex_land: {
      const int64_t a = !!eval(e.kids[0]);
      const int64_t b = !!eval(e.kids[1]);
      return a && b;
    }
    case ex_lor: {
      const int64_t a = !!eval(e.kids[0]);
      const int64_t b = !!eval(e.kids[1]);
      return a || b;
    }
    case ex_lt:
      return eval(e.kids[0]) < eval(e.kids[1]);
    case ex_le:
      return eval(e.kids[0]) <= eval(e.kids[1]);
    case ex_gt:
      return eval(e.kids[0]) > eval(e.kids[1]);
    case ex_ge:
      return eval(e.kids[0]) >= eval(e.kids[1]);
    case ex_eq:
      return eval(e.kids[0]) == eval(e.kids[1]);
    case ex_ne:
      return eval(e.kids[0]) != eval(e.kids[1]);
    }
    return 0;
  }

  void run() noexcept {
    env.assign(pg->var_names.size(), 0);
    uintlen_t b = 0;
    uint64_t guard = 0;
    while (guard++ < 100000 && b < pg->blocks.size()) {
      const block_t &blk = pg->blocks[b];
      uintlen_t next = uintlen_t(-1);
      for (const op_t &op : blk.ops) {
        if (op_assign == op.kind)
          env[op.var] = eval(op.rhs);
        else if (op_print == op.kind)
          prints.emplace_back(uintlen_t(prints.size()), eval(op.rhs));
        else
          next = eval(op.rhs) ? 0u : 1u;
      }
      if (blk.succ.empty())
        break;
      b = blk.succ[uintlen_t(-1) == next ? 0 : next];
    }
  }
};

// ----------------------------------------------------------- the compile face

struct compiled_t {
  program_t pg{};
  def_graph_t dg{};
  analysis_t an{};
  std::vector<model_t> models{}; // per print site
  bool ok{true};
};

inline compiled_t compile(std::string_view src) noexcept {
  compiled_t out{};
  bool bad = false;
  const std::vector<stmt_t> body = parse_program(src, bad);
  out.ok = !bad;
  if (bad)
    return out;
  out.pg = lower_program(body, src);
  bool gok = false;
  out.dg = build_def_graph(out.pg, gok);
  out.ok = gok;
  if (!gok)
    return out;
  out.an.pg = &out.pg;
  out.an.dg = &out.dg;
  const auto forest = make_basic_forest<version_v>(out.dg.rows);
  // THE TWO-PASS ( the author 's asks -- first analize what the targets
  // should be , use update_dominance_scc_analysis 's result to build the
  // seed ) : the probe words answer the operands ' constness ( the const
  // folds -- the literals , the const expressions , the copies of consts )
  // , then the mul seeds r cut -- BOTH-NON-CONST ? poly else mul ( the
  // author 's simpler form : the mul by non const is the poly class , the
  // const multiplier keeps the mul class ) . the neg stays the const -1
  // scale . the final faces then ride the refined seeds .
  {
    const la_draft_t probe = la_draft_t::make(forest, out.dg.seeds);
    auto const_side = [&](uintlen_t a) noexcept {
      const la_def_t w = probe.analysis_of_def[a];
      return w.is_constlike() || w.is_uninitialized();
    };
    for (uintlen_t d = 0; d < out.dg.defs.size(); ++d) {
      if (def_rec_t::ev_mul != out.dg.defs[d].eval)
        continue;
      bool nonconst = true;
      for (uintlen_t a : out.dg.defs[d].args)
        nonconst = nonconst && !const_side(a);
      out.dg.seeds[d] = nonconst ? la_def_t::make_polynomial()
                                 : la_def_t::make_args_mult_by_consts();
    }
  }
  out.an.eager = la_draft_t::make_oracle(forest, out.dg.seeds);
  out.an.fixpoint = la_draft_t::make(forest, out.dg.seeds);
  out.an.faces_agree =
      out.an.eager.analysis_of_def == out.an.fixpoint.analysis_of_def;
  out.ok = out.ok && out.an.faces_agree;
  symbolic_t sym{&out.dg, {}, {}};
  sym.memo.assign(out.dg.defs.size(), {});
  sym.color.assign(out.dg.defs.size(), 0);
  for (const def_graph_t::site_t &s : out.dg.sites)
    out.models.push_back(sym.eval(s.def));
  return out;
}

inline int64_t eval_poly(const model_t &m, int64_t x) noexcept {
  if (m.general)
    return 0;
  if (uintlen_t(-1) == m.param)
    return m.poly.empty() ? 0 : m.poly[0];
  int64_t acc = 0;
  for (uintlen_t i = m.poly.size(); i-- > 0;)
    acc = acc * x + m.poly[i];
  return acc;
}

// the differential : the interpreted program output == the model at the
// sample inputs , every print site with a poly model , every sample .
inline bool differential(const compiled_t &c,
                         const std::vector<std::vector<int64_t>> &samples,
                         std::string &why) noexcept {
  for (const std::vector<int64_t> &in : samples) {
    interp_t it{&c.pg, {}, &in, {}, {}, {}};
    it.run();
    if (it.prints.size() != c.models.size()) {
      why = "the print-site count mismatch";
      return false;
    }
    for (uintlen_t s = 0; s < it.prints.size(); ++s) {
      const model_t &m = c.models[s];
      if (m.general)
        continue;
      const int64_t want =
          eval_poly(m, m.param < c.dg.defs.size() &&
                               def_rec_t::ev_input == c.dg.defs[m.param].eval &&
                               c.dg.defs[m.param].ordinal < in.size()
                           ? in[c.dg.defs[m.param].ordinal]
                           : 0);
      if (want != it.prints[s].second) {
        why = "the site " + std::to_string(s) +
              " : the model != the interpreted value";
        return false;
      }
    }
  }
  return true;
}

inline const char *word_op_class(la_def_t::op_flag_e op) noexcept {
  switch (op) {
  case la_def_t::args_only_added_op:
    return "add ( the args only added )";
  case la_def_t::args_mult_by_consts_op:
    return "mult ( the args multiplied by consts )";
  case la_def_t::linear_transformation_op:
    return "add_mult ( the linear transformation )";
  case la_def_t::select_merge_op:
    return "phi ( the merge join )";
  case la_def_t::polynomial_op:
    return "poly ( the mul by non const )";
  default:
    return "pure ( the general pure function )";
  }
}

inline const char *word_class(const la_def_t &w) noexcept {
  if (w.is_impure())
    return "impure ( the root )";
  if (w.is_const())
    return "const ( the folded constant )";
  if (w.is_dependent_const())
    return "const ( the dependent fold )";
  if (w.is_uninitialized())
    return "uninit";
  if (w.is_alias())
    return "copy ( the collapsed alias )";
  return word_op_class(w.op());
}

// the site 's reported word : the composed class ( the terminal families
// keep their own glosses ) .
inline const char *composed_class(const analysis_t &an, uintlen_t d) noexcept {
  const analysis_t::composed_t cw = an.composed(d);
  if (la_def_t::impure_or_constlike_op == cw.op)
    return word_class(an.word(d));
  return word_op_class(cw.op);
}

inline void print_model(const model_t &m, const def_graph_t &dg) noexcept {
  if (m.general) {
    printf("general ( %s ) -- no finite model\n", m.why);
    return;
  }
  if (uintlen_t(-1) == m.param) {
    printf("the constant %lld\n", (long long)(m.poly.empty() ? 0 : m.poly[0]));
    return;
  }
  printf("f ( x%u ) = ", (unsigned)dg.defs[m.param].ordinal);
  bool any = false;
  for (uintlen_t i = 0; i < m.poly.size(); ++i) {
    const int64_t c = m.poly[i];
    if (!c)
      continue;
    printf(any ? " + " : "");
    if (i)
      printf("%lld*x^%u", (long long)c, (unsigned)i);
    else
      printf("%lld", (long long)c);
    any = true;
  }
  printf(any ? "\n" : "0\n");
}

inline void print_report(const compiled_t &c) noexcept {
  uintlen_t phis = 0;
  for (const def_rec_t &r : c.dg.defs)
    if (def_rec_t::ev_phi == r.eval)
      ++phis;
  printf("== the program : %u blocks , %u vars , %u defs , %u phis ==\n",
         (unsigned)c.pg.blocks.size(), (unsigned)c.pg.var_names.size(),
         (unsigned)c.dg.defs.size(), (unsigned)phis);
  printf("== the analysis : eager == fixpoint : %s ==\n",
         c.an.faces_agree ? "YES" : "NO");
  for (uintlen_t s = 0; s < c.dg.sites.size(); ++s) {
    const analysis_t::composed_t cw = c.an.composed(c.dg.sites[s].def);
    printf("print #%u : the word %s", (unsigned)(s + 1),
           composed_class(c.an, c.dg.sites[s].def));
    if (uintlen_t(-1) != cw.root && la_def_t::impure_or_constlike_op != cw.op)
      printf(" , the parameter d%u", (unsigned)cw.root);
    printf(" ; the model : ");
    print_model(c.models[s], c.dg);
  }
}

// ------------------------------------------------------------- the test face

inline int run_minijz_compiler_test() noexcept {
  const std::string_view demo1 = "x = input();\n"
                                 "y = x*x + 2*x + 1;\n"
                                 "print(y);\n"
                                 "print(x + 0);\n";
  const std::string_view demo2 =
      "x = input();\n"
      "if (x > 3) { y = x*2; } else { y = x + 5; }\n"
      "print(y);\n"
      "if (x > 0) { z = x + 1; } else { z = x + 1; }\n"
      "print(z);\n";
  const std::string_view demo3 = "x = input();\n"
                                 "s = 0;\n"
                                 "i = 0;\n"
                                 "while (i < x) { s = s + i; i = i + 1; }\n"
                                 "print(s);\n"
                                 "print(i);\n";
  const std::string_view demo4 = "y = 3;\n"
                                 "z = y;\n"
                                 "w = z*2;\n"
                                 "print(w);\n";
  const std::string_view demo5 = "a = input();\n"
                                 "b = input();\n"
                                 "print(a*2 + b);\n";
  struct demo_t {
    std::string_view src;
    const char *name;
    uintlen_t min_models; // the pinned poly sites
  };
  const demo_t demos[]{{demo1, "the straight-line seat", 2},
                       {demo2, "the branch join seat", 1},
                       {demo3, "the loop seat", 0},
                       {demo4, "the const fold seat", 1},
                       {demo5, "the two-parameter seat", 0}};
  const std::vector<int64_t> sample_pool{0, 1, -1, 3, 7, -5};
  std::vector<std::vector<int64_t>> samples{};
  for (int64_t v : sample_pool)
    samples.push_back({v, -v});
  uintlen_t failures = 0;
  for (const demo_t &demo : demos) {
    const compiled_t c = compile(demo.src);
    if (!c.ok) {
      printf("FAIL %s : the compile\n", demo.name);
      ++failures;
      continue;
    }
    uintlen_t poly_sites = 0;
    for (const model_t &m : c.models)
      if (!m.general)
        ++poly_sites;
    if (poly_sites < demo.min_models) {
      printf("FAIL %s : only %u model sites\n", demo.name,
             (unsigned)poly_sites);
      ++failures;
    }
    std::string why{};
    if (!differential(c, samples, why)) {
      printf("FAIL %s : %s\n", demo.name, why.c_str());
      ++failures;
    } else {
      printf("PASS %s ( %u sites , %u finite models )\n", demo.name,
             (unsigned)c.models.size(), (unsigned)poly_sites);
    }
  }
  // the pinned seats : the exact forms .
  {
    const compiled_t c = compile(demo1);
    const model_t &m = c.models[0];
    if (m.general || 3 != m.poly.size() || 1 != m.poly[0] || 2 != m.poly[1] ||
        1 != m.poly[2]) {
      printf("FAIL the exact poly : (x+1)^2\n");
      ++failures;
    } else {
      printf("PASS the exact poly : y = x^2 + 2x + 1 ( the word : %s )\n",
             composed_class(c.an, c.dg.sites[0].def));
    }
  }
  {
    const compiled_t c = compile(demo4);
    const model_t &m = c.models[0];
    if (m.general || 1 != m.poly.size() || 6 != m.poly[0]) {
      printf("FAIL the const fold\n");
      ++failures;
    } else {
      printf("PASS the const fold : w = 6 ( the word : %s )\n",
             composed_class(c.an, c.dg.sites[0].def));
    }
  }
  {
    const compiled_t c = compile(demo2);
    if (!c.models[0].general || c.models[1].general) {
      printf("FAIL the branch join story\n");
      ++failures;
    } else {
      printf("PASS the branch join : the split degrades , the equal joins\n");
    }
  }
  {
    const compiled_t c = compile(demo3);
    if (!c.models[0].general || !c.models[1].general) {
      printf("FAIL the loop story ( the loop-carried must degrade )\n");
      ++failures;
    } else {
      printf("PASS the loop : both sites the honest general ( %s / %s )\n",
             c.models[0].why, c.models[1].why);
    }
  }
  {
    const compiled_t c = compile(demo5);
    if (!c.models[0].general) {
      printf("FAIL the two-parameter seat ( the univariate bound )\n");
      ++failures;
    } else {
      printf("PASS the two-parameter mix : the honest general\n");
    }
  }
  // the taxonomy seat ( the author 's 024b535 statement , verbatim ) : ADD
  // when the args r only added , MUL when the args r multiplied by consts
  // , ADD_MUL for a linear transformation , POLY for x*x ( the mul by
  // non const ) -- the composed word of the print site .
  {
    struct tax_seat_t {
      const char *src;
      la_def_t::op_flag_e want;
      const char *name;
    };
    const tax_seat_t seats[] = {
        {"x = input();\nprint(x + 1);\n", la_def_t::args_only_added_op, "ADD"},
        {"x = input();\nprint(2 * x);\n", la_def_t::args_mult_by_consts_op,
         "MUL"},
        {"x = input();\nprint(2 * x + 3);\n",
         la_def_t::linear_transformation_op, "ADD_MUL"},
        {"x = input();\nprint(2 * (x + 1));\n",
         la_def_t::linear_transformation_op, "ADD_MUL"},
        {"x = input();\nprint(x * x);\n", la_def_t::polynomial_op, "POLY"},
        {"x = input();\nprint((x + 1) * (x + 1));\n", la_def_t::polynomial_op,
         "POLY"},
        {"x = input();\ny = x*x + 2*x + 1;\nprint(y);\n",
         la_def_t::polynomial_op, "POLY"},
    };
    for (const tax_seat_t &t : seats) {
      const compiled_t c = compile(t.src);
      const bool pass = c.ok && 1 == c.dg.sites.size() &&
                        t.want == c.an.composed(c.dg.sites[0].def).op;
      printf("%s the taxonomy %s seat\n", pass ? "PASS" : "FAIL", t.name);
      failures += uintlen_t(!pass);
    }
  }
  return int(failures);
}

// ------------------------------------------------------------- the fuzz face

// THE FUZZ ( the author 's 25145a9 ask ) : ( 1 ) THE UNIVARIATE TAXONOMY
// DRAWS -- random + - * ( and the unary neg ) trees over one input , the
// AST-level oracle ( the same join semantics the ladder spells : the
// const-only subtrees answer the constlike class , the nonconst*nonconst
// products answer POLY , the const-multiplied sides keep MULT and compose
// -- add over mult = the linear transformation ) checked against the
// composed word of the print site + the differential ; ( 2 ) THE RANDOM
// PROGRAMS ( the assigns / the if / else / the counter-guarded whiles /
// the prints , the exprs over the vars + consts + input ( ) ) -- the
// eager == fixpoint criterion ( inside the compile 's ok ) + THE
// DIFFERENTIAL ( the interpreted output == the model at the samples ,
// every finite-model site , every sample ) .
inline int run_minijz_compiler_fuzz(uintlen_t taxonomy_draws,
                                    uintlen_t program_draws,
                                    uint64_t seed) noexcept {
  uint64_t lcg = seed;
  auto next_u = [&]() noexcept {
    lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
    return lcg >> 33;
  };
  auto pick = [&](uint64_t n) noexcept { return uintlen_t(next_u() % n); };
  uintlen_t failures = 0;
  uintlen_t taxonomy_checks = 0;
  uintlen_t program_checks = 0;
  struct gen_t {
    std::string text{};
    la_def_t::op_flag_e cls{};
    bool has_x{};
  };
  auto gen = [&](auto &&self, uintlen_t depth) noexcept -> gen_t {
    if (!depth || pick(4) < 2) {
      if (pick(2))
        return {"x", la_def_t::impure_or_constlike_op, true};
      return {std::to_string(pick(10)), la_def_t::impure_or_constlike_op,
              false};
    }
    switch (pick(5)) {
    case 0:
    case 1: { // the add / the sub family
      gen_t a = self(self, depth - 1);
      gen_t b = self(self, depth - 1);
      const bool sub = 1 == pick(2);
      const gen_t out{
          "(" + a.text + (sub ? " - " : " + ") + b.text + ")",
          la_def_t::join_op(
              la_def_t::join_op(la_def_t::args_only_added_op, a.cls), b.cls),
          a.has_x || b.has_x};
      if (!out.has_x)
        return {"(" + a.text + (sub ? " - " : " + ") + b.text + ")",
                la_def_t::impure_or_constlike_op, false};
      return out;
    }
    case 2:
    case 3: { // the mul taxonomy : both-non-const ? poly else mul
      gen_t a = self(self, depth - 1);
      gen_t b = self(self, depth - 1);
      const std::string text = "(" + a.text + " * " + b.text + ")";
      if (!a.has_x && !b.has_x)
        return {text, la_def_t::impure_or_constlike_op, false};
      if (!b.has_x)
        return {text,
                la_def_t::join_op(la_def_t::args_mult_by_consts_op, a.cls),
                true};
      if (!a.has_x)
        return {text,
                la_def_t::join_op(la_def_t::args_mult_by_consts_op, b.cls),
                true};
      return {text, la_def_t::polynomial_op, true};
    }
    default: { // the unary neg : the const -1 scale
      gen_t a = self(self, depth - 1);
      const std::string text = "(-(" + a.text + "))";
      if (!a.has_x)
        return {text, la_def_t::impure_or_constlike_op, false};
      return {text, la_def_t::join_op(la_def_t::args_mult_by_consts_op, a.cls),
              true};
    }
    }
    return {};
  };
  const std::vector<std::vector<int64_t>> samples{{0, 1, -1, 3, 7, -5, 2, -4},
                                                  {5, -3, 1, 0, 9, -7, 2, 2},
                                                  {1, 1, 1, 1, 1, 1, 1, 1}};
  // ( 1 ) the univariate taxonomy draws .
  for (uintlen_t i = 0; i < taxonomy_draws; ++i) {
    const gen_t e = gen(gen, 2 + pick(4));
    std::string src = "x = input();\nprint(";
    src += e.text;
    src += ");\n";
    const compiled_t c = compile(src);
    ++taxonomy_checks;
    if (!c.ok || 1 != c.dg.sites.size() ||
        e.cls != c.an.composed(c.dg.sites[0].def).op) {
      printf("FAIL the taxonomy draw %u : %s\n", (unsigned)i, src.c_str());
      ++failures;
      continue;
    }
    std::string why{};
    if (!differential(c, samples, why)) {
      printf("FAIL the taxonomy draw %u : %s ( %s )\n", (unsigned)i,
             src.c_str(), why.c_str());
      ++failures;
    }
  }
  // ( 2 ) the random programs : the control flow + the multi-var mix .
  // the var names r letters only ( the lexer 's ident is letter+underscore )
  // , the while counter rides its own name .
  const char *const var_names = "abcde";
  auto var_name = [&](uintlen_t v) noexcept {
    return std::string(1, var_names[v]);
  };
  auto gen_expr = [&](auto &&self, uintlen_t vars, uintlen_t depth,
                      bool top) noexcept -> std::string {
    if (!depth || pick(4) < 2) {
      switch (pick(3)) {
      case 0: // the input ( ) leaf rides the always-executed statements
              // only : the dynamic consumption order must match the static
              // ordinals for the differential
        if (top)
          return "input()";
        return var_name(pick(vars));
      case 1:
        return var_name(pick(vars));
      default:
        return std::to_string(pick(10));
      }
    }
    switch (pick(4)) {
    case 0:
    case 1: {
      const std::string a = self(self, vars, depth - 1, top);
      const std::string b = self(self, vars, depth - 1, top);
      return "(" + a + (pick(2) ? " + " : " - ") + b + ")";
    }
    case 2: {
      const std::string a = self(self, vars, depth - 1, top);
      const std::string b = self(self, vars, depth - 1, top);
      const char *op = " + ";
      switch (pick(4)) {
      case 1:
        op = " - ";
        break;
      case 2:
        op = " * ";
        break;
      case 3:
        op = " / ";
        break;
      }
      return "(" + a + op + b + ")";
    }
    default:
      return "(-(" + self(self, vars, depth - 1, top) + "))";
    }
  };
  auto gen_cond = [&](uintlen_t vars) noexcept {
    const std::string a =
        pick(2) ? var_name(pick(vars)) : std::to_string(pick(10));
    const std::string b =
        pick(2) ? var_name(pick(vars)) : std::to_string(pick(10));
    const char *op = " < ";
    switch (pick(4)) {
    case 1:
      op = " > ";
      break;
    case 2:
      op = " == ";
      break;
    case 3:
      op = " != ";
      break;
    }
    return "(" + a + op + b + ")";
  };
  // the while counters r per-depth fresh names ( q , r , s ) : a shared
  // counter would let the nested reset clobber the outer 's progress ( the
  // cap-burning nest ) , the depth bound keeps the total work small .
  const char *const counter_names = "qrs";
  auto gen_stmts = [&](auto &&self, uintlen_t vars, uintlen_t count, bool top,
                       uintlen_t depth, std::string &out) noexcept -> void {
    for (uintlen_t i = 0; i < count; ++i)
      switch (pick(5)) {
      case 0:
        out += var_name(pick(vars)) + " = " +
               gen_expr(gen_expr, vars, 1 + pick(3), top) + ";\n";
        break;
      case 1: // the prints stay top-level : the differential 's site count
              // is static , a branch-nested print would execute 0 or more
              // times
        if (top)
          out +=
              "print(" + gen_expr(gen_expr, vars, 1 + pick(3), true) + ");\n";
        break;
      case 2: {
        out += "if " + gen_cond(vars) + " { ";
        self(self, vars, 1 + pick(2), false, depth, out);
        out += " } else { ";
        self(self, vars, 1 + pick(2), false, depth, out);
        out += " }\n";
        break;
      }
      case 3: { // the fresh-counter while : terminates at every depth
        if (2 < depth) {
          out += var_name(pick(vars)) + " = " +
                 gen_expr(gen_expr, vars, 1 + pick(2), false) + ";\n";
          break;
        }
        const char cv = counter_names[depth];
        out += cv;
        out += " = 0;\nwhile (";
        out += cv;
        out += " < " + std::to_string(1 + pick(6)) + ") {\n";
        out += cv;
        out += " = ";
        out += cv;
        out += " + 1;\n";
        self(self, vars, pick(2), false, depth + 1, out);
        out += "}\n";
        break;
      }
      default:
        out += var_name(pick(vars)) + " = " +
               gen_expr(gen_expr, vars, 1 + pick(2), top) + ";\n";
        break;
      }
  };
  for (uintlen_t i = 0; i < program_draws; ++i) {
    std::string src{};
    const uintlen_t vars = 1 + pick(3);
    for (uintlen_t v = 0; v < vars; ++v)
      src += var_name(v) + " = input();\n";
    gen_stmts(gen_stmts, vars, 2 + pick(6), true, 0, src);
    const compiled_t c = compile(src);
    ++program_checks;
    if (!c.ok) {
      printf("FAIL the program draw %u : %s ( the compile )\n", (unsigned)i,
             src.c_str());
      ++failures;
      continue;
    }
    std::string why{};
    if (!differential(c, samples, why)) {
      printf("FAIL the program draw %u : %s ( %s )\n", (unsigned)i, src.c_str(),
             why.c_str());
      ++failures;
    }
  }
  printf("the minijz fuzz : %u taxonomy draws / %u program draws , %u checks"
         " , %u failures\n",
         (unsigned)taxonomy_draws, (unsigned)program_draws,
         (unsigned)(taxonomy_checks + program_checks), (unsigned)failures);
  return int(failures);
}

// ------------------------------------------------------------- the CLI face

inline int run_minijz_main(int argc, char **argv) noexcept {
  if (2 != argc) {
    printf("usage : %s <program.minijz>\n"
           "the models print first , then the interpret runs --\n"
           "every input ( ) reads one line from stdin\n",
           argc ? argv[0] : "minijz");
    return 2;
  }
  FILE *f = fopen(argv[1], "rb");
  if (!f) {
    printf("cannot read %s\n", argv[1]);
    return 2;
  }
  std::string src{};
  char buf[4096];
  size_t n = 0;
  while ((n = fread(buf, 1, sizeof buf, f)))
    src.append(buf, n);
  fclose(f);
  const compiled_t c = compile(src);
  if (!c.ok) {
    printf("the compile failed\n");
    return 1;
  }
  print_report(c);
  printf("== the interpret ( stdin feeds input ( ) , EOF reads 0 ) ==\n");
  std::vector<int64_t> inputs{};
  long long v = 0;
  while (scanf("%lld", &v) == 1)
    inputs.push_back(int64_t(v));
  interp_t it{&c.pg, {}, &inputs, {}, {}, {}};
  it.run();
  for (const auto &p : it.prints)
    printf("print #%u : %lld\n", (unsigned)(p.first + 1), (long long)p.second);
  return 0;
}

} // namespace minijz_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_minijz_compiler(int argc, char **argv) {
  // no args = the self-test battery ( the ctest face ) ; a file arg =
  // the interpreter door ( run_minijz_main -- its stdin REPL ) .
  if (argc < 2)
    return minijz_ns::run_minijz_compiler_test();
  return minijz_ns::run_minijz_main(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_minijz_compiler_FILE_
