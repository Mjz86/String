
#ifndef MJZ_MCC_SRC_CODEGEN_cgen_FILE_
#define MJZ_MCC_SRC_CODEGEN_cgen_FILE_
#include "../parser/context.hpp"

namespace mcc::codegen_ns {
using namespace mcc::parser_ns;

// THE CODEGEN DRAFT ( the author 's 13f3499 ask : a new component for
// code gen , output C , i kinda want to see somthing that runs ) .
// the C backend -- the AST walker emitting C99 over the SAME front end
// ( the parser 's fixed slot layout + the intern tables ) , post-parser
// only ( the b4f8913 ask : MINIMAL parser/lexer change ) , everything
// MJZ_CX_FN ( truly constexpr , txt only -- the ncx file doors + the
// clang/gcc compile live in parse.hpp ) .
//
// the subset : fn defs ( the typed params + the ret slot + the ` = expr `
// expression bodies ) , the FORWARD DECLS ( the 64c9056 ask : a bodiless
// fn -- the none-sentinel body slot -- emits the C prototype ) , let
// decls , calls , the binary ops , if/else + while + blocks + the
// literals . the builtins ( the be541e9 universe ) : print -> printf
// ( %s for the string literals , %d else , one line per arg ) , input ->
// the __mcc_input prelude helper -- a user fn with a REAL body of the
// same name OVERRIDES the builtin . the typedef prelude carries the
// type decls ( i8..f64 , str ) so the colony type names pass through
// to C as-is .
// the tree 's LAST expression of a ret-typed fn body becomes the return
// ( the bare trailing expr ) , the statement wrappers ( the exprstmt
// semicolons ) r transparent , the anonymous blocks r C blocks , the
// block scoping matches C 's .
struct cgen_t {
  parser_ns::scope_context_t &sc;
  bool user_print{false};
  bool user_input{false};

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
  MJZ_CX_FN str_t esc(str_t v) const noexcept {
    str_t out{};
    for (char c : v) {
      switch (c) {
      case '\n':
        out += "\\n"_str;
        continue;
      case '\t':
        out += "\\t"_str;
        continue;
      case '\r':
        out += "\\r"_str;
        continue;
      case '\\':
        out += "\\\\"_str;
        continue;
      case '\"':
        out += "\\\""_str;
        continue;
      default:
        break;
      }
      if (uint8_t(c) < 32u || uint8_t(c) > 126u)
        out += format("\\x{:02x}"_fmt, uint8_t(c));
      else
        out += c;
    }
    return out;
  }
  MJZ_CX_FN bool is_str(const parser_ns::AST_node_t &n) const noexcept {
    return n.state == keyword_e::string_quote_token ||
           n.state == keyword_e::char_quote_token ||
           n.state == keyword_e::raw_string_token;
  }
  MJZ_CX_FN str_t c_type(str_t name) const noexcept {
    if (name == "i8"_str || name == "i16"_str || name == "i32"_str ||
        name == "i64"_str || name == "u32"_str || name == "u64"_str ||
        name == "f32"_str || name == "f64"_str || name == "str"_str ||
        name == "void"_str)
      return name;
    return "int"_str;
  }
  MJZ_CX_FN str_t c_op(str_t s) const noexcept {
    if (s == "and"_str)
      return "&&"_str;
    if (s == "or"_str)
      return "||"_str;
    return s;
  }
  // the grouping paren : ( expr ) -- a left_paren with ONE kid . the
  // calls carry 2+ kids ( the callee first ) , the multi-args ride ONE
  // comma node
  MJZ_CX_FN uintlen_t group_payload(uintlen_t e_i) const noexcept {
    const parser_ns::AST_node_t &e = node(e_i);
    if (e.state == keyword_e::left_paren_token) {
      auto kids = parse_output_base_t::children_ids_of(e);
      if (kids.size() == 1)
        return sc.id_areana[*kids.begin()];
    }
    return e_i;
  }
  // the statement wrapper unwrap : the exprstmt semicolons ( ; [ stmt ] )
  MJZ_CX_FN uintlen_t statement_payload(uintlen_t stmt_i) const noexcept {
    while (node(stmt_i).state == keyword_e::semicolon_token) {
      auto kids = parse_output_base_t::children_ids_of(node(stmt_i));
      if (!kids.size())
        break;
      stmt_i = sc.id_areana[*kids.begin()];
    }
    return stmt_i;
  }
  // the param list : slot 5 's statements , each param 's leading
  // identifier + the optional : type
  MJZ_CX_FN std::vector<tuple_t<str_t, str_t>>
  params_of(const parser_ns::AST_node_t &fn_node) const noexcept {
    std::vector<tuple_t<str_t, str_t>> ret{};
    if (fn_node.id_of_children.n < 6)
      return ret;
    uintlen_t params_i = sc.id_areana[fn_node.id_of_children.i + 5];
    const parser_ns::AST_node_t &params = node(params_i);
    if (params.state != keyword_e::left_paren_token)
      return ret;
    for (uintlen_t pid : parse_output_base_t::children_ids_of(params)) {
      uintlen_t stmt_i = sc.id_areana[pid];
      const parser_ns::AST_node_t &stmt = node(stmt_i);
      if (!stmt.id_of_children.n) {
        // the bare param : y
        if (stmt.state == keyword_e::identifier_token)
          ret.push_back({src_of(stmt), "int"_str});
        continue;
      }
      // the flat comma : the operands r the params
      std::vector<uintlen_t> list{};
      if (stmt.state == keyword_e::comma_token)
        for (uintlen_t cid : parse_output_base_t::children_ids_of(stmt))
          list.push_back(sc.id_areana[cid]);
      else
        list.push_back(stmt_i);
      for (uintlen_t param_i : list) {
        const parser_ns::AST_node_t &param = node(param_i);
        if (param.state == keyword_e::colon_token &&
            1 < param.id_of_children.n) {
          // the named + typed param : x : i32
          const parser_ns::AST_node_t &name_n =
              node(sc.id_areana[param.id_of_children.i]);
          if (!name_n.is_identifier())
            continue;
          str_t type =
              c_type(src_of(node(sc.id_areana[param.id_of_children.i + 1])));
          ret.push_back({src_of(name_n), type});
          continue;
        }
        if (param.state == keyword_e::identifier_token)
          ret.push_back({src_of(param), "int"_str});
      }
    }
    return ret;
  }

  MJZ_CX_FN void expr(str_t &out, uintlen_t n_i) const noexcept {
    const parser_ns::AST_node_t &n = node(n_i);
    if (!n.is_lexical()) {
      out += "0"_str;
      return;
    }
    switch (n.state) {
    case keyword_e::identifier_token: {
      str_t name = src_of(n);
      if (name == "print"_str && !user_print) {
        out += "printf"_str;
      } else if (name == "input"_str && !user_input) {
        out += "__mcc_input"_str;
      } else {
        out += name;
      }
      return;
    }
    case keyword_e::number_token:
      out += src_of(n);
      return;
    case keyword_e::char_quote_token:
    case keyword_e::string_quote_token:
    case keyword_e::raw_string_token: {
      out += "\""_str;
      out += esc(sc.name_of_lex_tkn(n.token_index));
      out += "\""_str;
      return;
    }
    default:
      break;
    }
    auto kids = parse_output_base_t::children_ids_of(n);
    switch (n.state) {
    case keyword_e::add_token:
    case keyword_e::sub_token:
    case keyword_e::multiply_token:
    case keyword_e::divide_token:
    case keyword_e::modulus_token:
    case keyword_e::less_than_token:
    case keyword_e::greater_than_token:
    case keyword_e::less_equal_token:
    case keyword_e::greater_equal_token:
    case keyword_e::equal_token:
    case keyword_e::not_equal_token:
    case keyword_e::logical_and_token:
    case keyword_e::logical_or_token:
    case keyword_e::assign_token: {
      if (kids.size() < 2)
        break;
      out += "("_str;
      expr(out, sc.id_areana[kids.begin()[0]]);
      out += " "_str + c_op(src_of(n)) + " "_str;
      expr(out, sc.id_areana[kids.begin()[1]]);
      out += ")"_str;
      return;
    }
    case keyword_e::left_paren_token: {
      if (!kids.size()) {
        out += "()"_str;
        return;
      }
      if (kids.size() == 1) {
        // the grouping paren : ( expr )
        out += "("_str;
        expr(out, sc.id_areana[*kids.begin()]);
        out += ")"_str;
        return;
      }
      // the call : the callee + the args ( the multi-args ride one comma )
      expr(out, sc.id_areana[kids.begin()[0]]);
      out += "("_str;
      bool first{true};
      for (uintlen_t ki = 1; ki < kids.size(); ++ki) {
        uintlen_t a_i = sc.id_areana[kids.begin()[ki]];
        if (node(a_i).state == keyword_e::comma_token) {
          for (uintlen_t cid :
               parse_output_base_t::children_ids_of(node(a_i))) {
            if (!first)
              out += ", "_str;
            first = false;
            expr(out, sc.id_areana[cid]);
          }
        } else {
          if (!first)
            out += ", "_str;
          first = false;
          expr(out, a_i);
        }
      }
      out += ")"_str;
      return;
    }
    case keyword_e::kw_if_token: {
      // the if expression : if ( cond ) then else -- the C ternary
      if (kids.size() < 2)
        break;
      out += "("_str;
      expr(out, group_payload(sc.id_areana[kids.begin()[0]]));
      out += ") ? ("_str;
      expr(out, sc.id_areana[kids.begin()[1]]);
      out += ") : ("_str;
      if (2 < kids.size())
        expr(out, sc.id_areana[kids.begin()[2]]);
      else
        out += "0"_str;
      out += ")"_str;
      return;
    }
    default:
      break;
    }
    // the fallback : the first child
    if (kids.size())
      expr(out, sc.id_areana[*kids.begin()]);
  }

  // print ( args ) : the literal-strings -> %s , the rest -> %d ( the
  // DRAFT shape : one printed line per arg )
  MJZ_CX_FN void print_arg(str_t &out, uintlen_t a_i) const noexcept {
    if (is_str(node(a_i))) {
      out += "printf(\"%s\\n\", "_str;
      expr(out, a_i);
      out += ")"_str;
      return;
    }
    out += "printf(\"%d\\n\", (int)("_str;
    expr(out, a_i);
    out += "))"_str;
  }
  MJZ_CX_FN void print_call(str_t &out, uintlen_t call_i) const noexcept {
    auto kids = parse_output_base_t::children_ids_of(node(call_i));
    if (kids.size() < 2) {
      out += "printf(\"\\n\");"_str;
      return;
    }
    for (uintlen_t ki = 1; ki < kids.size(); ++ki) {
      uintlen_t a_i = sc.id_areana[kids.begin()[ki]];
      if (node(a_i).state == keyword_e::comma_token) {
        for (uintlen_t cid : parse_output_base_t::children_ids_of(node(a_i))) {
          print_arg(out, sc.id_areana[cid]);
          out += ";"_str;
        }
      } else {
        print_arg(out, a_i);
        out += ";"_str;
      }
    }
  }

  MJZ_CX_FN void statement(str_t &out, uintlen_t n_i) const noexcept {
    const parser_ns::AST_node_t &n = node(n_i);
    switch (n.state) {
    case keyword_e::semicolon_token: {
      auto kids = parse_output_base_t::children_ids_of(n);
      if (!kids.size()) {
        out += ";"_str;
        return;
      }
      // the exprstmt wrapper : the payload self-terminates
      for (uintlen_t kid : kids)
        statement(out, sc.id_areana[kid]);
      return;
    }
    case keyword_e::kw_let_token: {
      auto kids = parse_output_base_t::children_ids_of(n);
      if (!kids.size())
        return;
      uintlen_t init_i = sc.id_areana[*kids.begin()];
      const parser_ns::AST_node_t &init = node(init_i);
      if (init.state == keyword_e::colon_token && init.id_of_children.n >= 2) {
        // let name : type = init
        str_t type =
            c_type(src_of(node(sc.id_areana[init.id_of_children.i + 1])));
        out += type + " "_str;
        expr(out, sc.id_areana[init.id_of_children.i]);
        out += " = "_str;
        if (2 < init.id_of_children.n)
          expr(out, sc.id_areana[init.id_of_children.i + 2]);
        else
          out += "0"_str;
        out += ";"_str;
        return;
      }
      if (init.state == keyword_e::assign_token && init.id_of_children.n >= 2) {
        // let name = init
        out += "int "_str;
        expr(out, sc.id_areana[init.id_of_children.i]);
        out += " = "_str;
        expr(out, sc.id_areana[init.id_of_children.i + 1]);
        out += ";"_str;
        return;
      }
      expr(out, init_i);
      out += ";"_str;
      return;
    }
    case keyword_e::left_curly_token: {
      out += "{"_str;
      for (uintlen_t kid : parse_output_base_t::children_ids_of(n)) {
        out += " "_str;
        statement(out, sc.id_areana[kid]);
      }
      out += " }"_str;
      return;
    }
    case keyword_e::kw_while_token: {
      auto kids = parse_output_base_t::children_ids_of(n);
      if (kids.size() < 2)
        return;
      out += "while ("_str;
      expr(out, group_payload(sc.id_areana[kids.begin()[0]]));
      out += ") "_str;
      statement(out, sc.id_areana[kids.begin()[1]]);
      return;
    }
    case keyword_e::kw_if_token: {
      auto kids = parse_output_base_t::children_ids_of(n);
      if (kids.size() < 2)
        return;
      out += "if ("_str;
      expr(out, group_payload(sc.id_areana[kids.begin()[0]]));
      out += ") "_str;
      statement(out, sc.id_areana[kids.begin()[1]]);
      if (2 < kids.size()) {
        out += " else "_str;
        statement(out, sc.id_areana[kids.begin()[2]]);
      }
      return;
    }
    default:
      break;
    }
    // the print builtin statement : the call whose callee is print
    auto kids = parse_output_base_t::children_ids_of(n);
    if (n.state == keyword_e::left_paren_token && kids.size() && !user_print) {
      const parser_ns::AST_node_t &callee = node(sc.id_areana[*kids.begin()]);
      if (callee.is_identifier() && src_of(callee) == "print"_str) {
        print_call(out, n_i);
        return;
      }
    }
    expr(out, n_i);
    out += ";"_str;
  }

  MJZ_CX_FN void
  fn_params(str_t &out,
            const std::vector<tuple_t<str_t, str_t>> &params) const noexcept {
    bool first{true};
    for (const auto &param : params) {
      if (!first)
        out += ", "_str;
      first = false;
      out += get<1>(param) + " "_str + get<0>(param);
    }
  }
  MJZ_CX_FN void fn_prototype(
      str_t &out, str_t name, str_t ret,
      const std::vector<tuple_t<str_t, str_t>> &params) const noexcept {
    out += ret + " "_str + name + "("_str;
    fn_params(out, params);
    out += ");\n"_str;
  }
  MJZ_CX_FN void
  emit_fn(str_t &out, uintlen_t fn_i, bool prototype,
          const std::vector<uintlen_t> &main_lets = {}) const noexcept {
    const parser_ns::AST_node_t &n = node(fn_i);
    auto kids = parse_output_base_t::children_ids_of(n);
    if (kids.size() < 9)
      return;
    uintlen_t id_i = sc.id_areana[kids.begin()[0]];
    if (!node(id_i).is_identifier())
      return;
    str_t name = src_of(node(id_i));
    auto params = params_of(n);
    // THE SLOT FORMS : the fn ALWAYS carries the 9 slots ( the fixed
    // layout ) -- the ` : ret ` absent = the ret slot is the none
    // sentinel . everything-is-an-expression : the last expr IS the
    // value , the none-ret default is int ( the comptime semantics :
    // every value int64 -- a declared : void stays void via c_type )
    str_t ret{"int"};
    if (8 <= kids.size()) {
      const parser_ns::AST_node_t &ret_slot =
          node(sc.id_areana[kids.begin()[6]]);
      if (ret_slot.is_lexical() &&
          ret_slot.state == keyword_e::identifier_token)
        ret = c_type(src_of(ret_slot));
    }
    uintlen_t body_i = sc.id_areana[kids.begin()[8]];
    const parser_ns::AST_node_t &body = node(body_i);
    // THE FORWARD DECL ( the 64c9056 ask ) : fn print ( ... ) ; -- the
    // body slot is the none sentinel , the C prototype
    if (prototype || body.is_none()) {
      fn_prototype(out, name, ret, params);
      return;
    }
    if (body.state == keyword_e::left_curly_token) {
      if (name == "main"_str) {
        out += "int main(int argc, char** argv) { (void)argc; (void)argv;"_str;
        // the non-constant root lets : the C globals need CONSTANT
        // initializers -- the call-inited lets ( the # fact ( 5 ) shape )
        // land in main 's prologue ( the colony 's order-independent
        // root lets mapped to the C pre-main run )
        for (uintlen_t let_i : main_lets) {
          out += " "_str;
          statement(out, let_i);
        }
        for (uintlen_t kid : parse_output_base_t::children_ids_of(body)) {
          out += " "_str;
          statement(out, sc.id_areana[kid]);
        }
        out += " return 0; }\n"_str;
        return;
      }
      out += ret + " "_str + name + "("_str;
      fn_params(out, params);
      out += ") {"_str;
      // the LAST child without the semicolon = the returned expression
      uintlen_t last_expr = uintlen_t(-1);
      auto body_kids = parse_output_base_t::children_ids_of(body);
      if (body_kids.size()) {
        uintlen_t last = sc.id_areana[body_kids.end()[-1]];
        if (node(last).state != keyword_e::semicolon_token)
          last_expr = last;
      }
      for (uintlen_t kid : body_kids) {
        uintlen_t stmt_i = sc.id_areana[kid];
        if (stmt_i == last_expr)
          break;
        out += " "_str;
        statement(out, stmt_i);
      }
      if (last_expr != uintlen_t(-1) && ret != "void"_str) {
        out += " return "_str;
        expr(out, last_expr);
        out += ";"_str;
      } else if (last_expr != uintlen_t(-1)) {
        out += " (void)("_str;
        expr(out, last_expr);
        out += ");"_str;
      }
      out += " }\n"_str;
      return;
    }
    // the expression body : fn f ( ) : t = expr ;
    out += ret + " "_str + name + "("_str;
    fn_params(out, params);
    out += ") { return "_str;
    expr(out, body_i);
    out += "; }\n"_str;
  }

  MJZ_CX_FN str_t run() noexcept {
    const parser_ns::AST_node_t &root = sc.processed_nodes;
    str_t out = "// the mcc C backend draft ( the codegen component ) \n"_str;
    out += "#include <stdio.h>\n"_str;
    out += "// the type decls ( the builtin universe 's types ) : \n"_str;
    out += "typedef signed char i8; typedef short i16; typedef int i32; "
           "typedef long long i64;\n"_str;
    out += "typedef unsigned u32; typedef unsigned long long u64; "
           "typedef float f32; typedef double f64;\n"_str;
    out += "typedef const char* str;\n"_str;
    out += "// the io builtin helper : \n"_str;
    out += "static int __mcc_input(void) { int x = 0; if (scanf(\"%d\", &x) "
           "!= 1) { x = 0; } return x; }\n"_str;
    out += "\n"_str;
    // the pre-pass : the prototypes ( the C decl-before-use -- the colony
    // 's order-independent root fns map to C prototypes first ) + the
    // builtin-override scan ( a user fn with a REAL body of a builtin
    // name wins over the builtin )
    for (uintlen_t kid : parse_output_base_t::children_ids_of(root)) {
      uintlen_t stmt_i = statement_payload(sc.id_areana[kid]);
      const parser_ns::AST_node_t &f = node(stmt_i);
      if (f.state != keyword_e::kw_fn_token)
        continue;
      auto f_kids = parse_output_base_t::children_ids_of(f);
      if (f_kids.size() < 9)
        continue;
      if (!node(sc.id_areana[f_kids.begin()[0]]).is_identifier())
        continue;
      str_t name = src_of(node(sc.id_areana[f_kids.begin()[0]]));
      const parser_ns::AST_node_t &body = node(sc.id_areana[f_kids.begin()[8]]);
      if (body.state != keyword_e::left_curly_token)
        continue;
      user_print |= name == "print"_str;
      user_input |= name == "input"_str;
      if (name != "main"_str)
        emit_fn(out, stmt_i, true);
    }
    // the definitions : the fns + the root lets ( the C globals ) + the
    // forward-decl prototypes ( the bodiless fns self-emit here ) . the
    // root lets split ( collected FIRST -- main may precede them ) : the
    // CONSTANT inits ( the numerals ) -> the C globals , the CALL inits
    // ( the # fact ( 5 ) shape ) -> main 's prologue ( the C global
    // initializers must be constant )
    std::vector<uintlen_t> main_lets{};
    for (uintlen_t kid : parse_output_base_t::children_ids_of(root)) {
      uintlen_t stmt_i = statement_payload(sc.id_areana[kid]);
      const parser_ns::AST_node_t &f = node(stmt_i);
      if (f.state != keyword_e::kw_let_token)
        continue;
      bool constant_init{};
      auto l_kids = parse_output_base_t::children_ids_of(f);
      if (l_kids.size()) {
        uintlen_t init_i = sc.id_areana[*l_kids.begin()];
        // the init : the assign ( x = init ) -- its rhs decides
        if (node(init_i).state == keyword_e::assign_token) {
          auto a_kids = parse_output_base_t::children_ids_of(node(init_i));
          if (1 < a_kids.size()) {
            uintlen_t rhs = sc.id_areana[a_kids.begin()[1]];
            constant_init = node(rhs).state == keyword_e::number_token;
          }
        }
      }
      if (!constant_init)
        main_lets.push_back(stmt_i);
    }
    for (uintlen_t kid : parse_output_base_t::children_ids_of(root)) {
      uintlen_t stmt_i = statement_payload(sc.id_areana[kid]);
      const parser_ns::AST_node_t &f = node(stmt_i);
      if (f.state == keyword_e::kw_fn_token)
        emit_fn(out, stmt_i, false, main_lets);
      else if (f.state == keyword_e::kw_let_token) {
        // the constant lets only here ( the call-inited ride main )
        bool constant_init{};
        auto l_kids = parse_output_base_t::children_ids_of(f);
        if (l_kids.size()) {
          uintlen_t init_i = sc.id_areana[*l_kids.begin()];
          if (node(init_i).state == keyword_e::assign_token) {
            auto a_kids = parse_output_base_t::children_ids_of(node(init_i));
            if (1 < a_kids.size())
              constant_init = node(sc.id_areana[a_kids.begin()[1]]).state ==
                              keyword_e::number_token;
          }
        }
        if (constant_init)
          statement(out, stmt_i);
      }
      // the other root statements ( the anonymous blocks ) r skipped :
      // C blocks r not file-scope-legal ( the DRAFT )
    }
    return out;
  }
};
}; // namespace mcc::codegen_ns

#endif // MJZ_MCC_SRC_CODEGEN_cgen_FILE_
