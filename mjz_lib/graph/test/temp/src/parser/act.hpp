

#ifndef MJZ_MCC_SRC_PARSER_ACT_FILE_
#define MJZ_MCC_SRC_PARSER_ACT_FILE_
#include "context.hpp"
#include "pratt.hpp"
#include "special.hpp"

namespace mcc::parser_ns {

MJZ_CX_FN scope_context_t::context_essentials_t
scope_context_t::context_essentials(uintlen_t nodes_index) noexcept {
  const AST_node_t &AST_node = node_areana[nodes_index];
  ast_node_context_t &ctx = node_context[nodes_index];
  uintlen_t parent_index = node_parent[nodes_index];
  ast_node_context_t &parent_ctx =
      parent_index == uintlen_t(-1) ? ctx : node_context[parent_index];
  auto children_ids_ = children_ids_of(AST_node);
  return {AST_node, ctx, parent_index, parent_ctx, children_ids_};
}

MJZ_CX_FN scope_context_t::context_essentials_t
scope_context_t::context_default(uintlen_t nodes_index) noexcept {
  auto [AST_node, ctx, parent_index, parent_ctx, children_ids_] =
      context_essentials(nodes_index);
  ctx = parent_ctx;
  return {AST_node, ctx, parent_index, parent_ctx, children_ids_};
}

MJZ_CX_FN void
scope_context_t::context_visit_id(conext_sensitive_t &conext_sensitive,
                                  uintlen_t nodes_index_id) noexcept {
  return context_visit(conext_sensitive, id_areana[nodes_index_id]);
}

MJZ_CX_FN void scope_context_t::context_visit_ids(
    conext_sensitive_t &conext_sensitive,
    const std::ranges::iota_view<mjz::uintlen_t, mjz::uintlen_t>
        &nodes_index_ids) noexcept {
  for (uintlen_t id : nodes_index_ids) {
    context_visit_id(conext_sensitive, id);
  }
}

MJZ_CX_FN bool parse_output_base_t::is_post_parse_started() const noexcept {
  return !!node_context.size();
}
MJZ_CX_FN void scope_context_t::context_pass() noexcept {
  asserts(node_areana.size(), "context_pass can only run after parser");
  asserts(!node_context.size(), "context_pass must run exactly once");
  node_parent = std::vector<uintlen_t>(node_areana.size(), uintlen_t(-1));
  node_context = std::vector<ast_node_context_t>(node_areana.size());
  token_pos = token_parent = token_grand_parent = node_areana.size() - 1;
  for (uintlen_t i{}; i < node_areana.size(); i++) {
    for (uintlen_t j : children_ids_of(node_areana[i])) {
      uintlen_t &jpar = node_parent[id_areana[j]];
      asserts(jpar == uintlen_t(-1));
      jpar = i;
    }
  }
  conext_sensitive_t conext_sensitive = root_entry_act();
  context_visit(conext_sensitive, token_pos);
  return root_exit_act(conext_sensitive);
}

MJZ_CX_FN void
scope_context_t::context_visit(conext_sensitive_t &conext_sensitive,
                               uintlen_t nodes_index) noexcept {
  MJZ_UNUSED recurse_garud_t rg{this};
  if (!rg)
    return;
  token_pos = nodes_index;
  return get_refconext_sensitive_spec_of(node_areana[nodes_index].state)
      .visit(*this, conext_sensitive, nodes_index);
}

template <keyword_e kw>
MJZ_CX_FN const conext_sensitive_spec_base_t *
get_conext_sensitive_spec_of_type() noexcept {
  if constexpr (std::derived_from<conext_sensitive_spec_t<kw>,
                                  conext_sensitive_spec_base_t>) {
    return &make_static_data(
        []() noexcept { return conext_sensitive_spec_t<kw>{}; });
  }
  return nullptr;
}

MJZ_CX_FN const conext_sensitive_spec_base_t *
get_conext_sensitive_spec_of(keyword_e state) noexcept {
  return make_static_data([]() noexcept {
    std::array<const conext_sensitive_spec_base_t *,
               lexer_ns::array_keywords_v.size()>
        ret{};
#define MJZ_MCC_LEX_conv_to_(X, Y, P, D)                                       \
  ret[+keyword_e::X] = get_conext_sensitive_spec_of_type<keyword_e::X>();

    MJZ_LEX_CONVS_STUFF_

#undef MJZ_MCC_LEX_conv_to_
    return ret;
  })[+state];
}
template <keyword_e kw>
MJZ_CX_FN const keyword_spec_base_t *get_keyword_spec_of_type() noexcept {
  if constexpr (std::derived_from<keyword_spec_t<kw>, keyword_spec_base_t>) {
    return &make_static_data([]() noexcept { return keyword_spec_t<kw>{}; });
  }
  return nullptr;
}

MJZ_CX_FN const keyword_spec_base_t *
get_keyword_spec_of(keyword_e state) noexcept {
  return make_static_data([]() noexcept {
    std::array<const keyword_spec_base_t *, lexer_ns::array_keywords_v.size()>
        ret{};
#define MJZ_MCC_LEX_conv_to_(X, Y, P, D)                                       \
  ret[+keyword_e::X] = get_keyword_spec_of_type<keyword_e::X>();

    MJZ_LEX_CONVS_STUFF_

#undef MJZ_MCC_LEX_conv_to_
    return ret;
  })[+state];
}

MJZ_CX_FN parse_output_base_t
eval_parse_file(const lexer_ns::file_t &file,
                const lexer_ns::lexer_output_base_t &lex_output) noexcept {

  parser_ns::scope_context_t sc{parser_ns::parser_lex_base_t{.file = file}};
  sc.lex_tokens = lex_output.text_groups;
  static_cast<lexer_ns::output_config_t &>(sc) =
      static_cast<const lexer_ns::output_config_t &>(lex_output);
  {
    MJZ_DO_PROFILE(" parse reserve ");
    sc.reserve_extra();
  }
  {
    MJZ_DO_PROFILE(" parse to tree ");
    sc.proccess_ast();
  }
  {
    MJZ_DO_PROFILE(" densify pass ");
    sc.densify_pass();
  }
  {
    MJZ_DO_PROFILE(" single file intern ");
    sc.intern_pass();
  }
  if (lex_output.post_parse) {
    MJZ_DO_PROFILE(" context pass ");
    sc.context_pass();
  }
  return sc;
}
}; // namespace mcc::parser_ns
#endif // MJZ_MCC_SRC_PARSER_ACT_FILE_