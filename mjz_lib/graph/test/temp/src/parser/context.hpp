

#ifndef MJZ_MCC_SRC_PARSER_PRATT_CONTEXT_FILE_
#define MJZ_MCC_SRC_PARSER_PRATT_CONTEXT_FILE_
#include "pratt.hpp"
namespace mcc::parser_ns {

/////////////////////////////////////////

struct scope_node_t {
  enum class visibility_tag_e : uint8_t {
    // 2 bits class visibility
    deleted_v = 0b00 << 0,
    private_v = 0b01 << 0,
    protected_v = 0b10 << 0,
    public_v = 0b11 << 0,
    // export vs internal 1 bit
    export_v = 1 << 2,
    // compiler only 1 bit
    implicit_v = 1 << 3,

    //////////// scope

    // 1 bit
    same_representitive_v = 1 << 4,

    ///////////// name
    // shadowing 2 bits
    // name must not exist in the parents.
    no_shadow_v = 0b00 << 4,
    // check name
    check_v = 0b01 << 4,
    // just lookup.
    lookup_v = 0b10 << 4,
    // name must exist in the parents.
    must_shadow_v = 0b11 << 4,
    // 2 bit
    ununique_v = 0b00 << 6,
    unique_local_v = 0b01 << 6,
    unique_child_v = 0b10 << 6,
    unique_local_child_v = 0b11 << 6,
  };

  // the 8 high bits are used as
  using tagged_uintlen_t = pair_t<uintlen_t, visibility_tag_e>;
  struct overload_t {
    uinthash_t name{};
    tagged_uintlen_t origin{};
    uintlen_t time{};
  };
  struct non_adl_lookup_data_t {
    uinthash_t name{};
    tagged_uintlen_t origin{};
    uintlen_t time{};
    tuple_t<uintlen_t, uintlen_t> distance{};
    uintlen_t result_scope{};
    uintlen_t first_result_index{};
    MJZ_CX_FN overload_t overload() const noexcept {
      return overload_t{.name{name}, .origin{origin}, .time = time};
    }
  };

  uintlen_t representative_scope{};
  tagged_uintlen_t taged_node_origin{};
  uintlen_t monotonic_timer{};
  std::vector<tagged_uintlen_t> parent_scopes{};
  // sorted hashes
  std::vector<overload_t> overload_sets{};
  std::vector<non_adl_lookup_data_t> non_adl_lookup{};

  MJZ_CX_FN static tagged_uintlen_t make_taged(uintlen_t origin,
                                               visibility_tag_e tag) noexcept {
    return {origin, tag};
  }
  MJZ_CX_FN static pair_t<uintlen_t, visibility_tag_e>
  decompose_taged(tagged_uintlen_t val) noexcept {
    return val;
  }
  MJZ_CX_FN void register_lookup(uinthash_t name,
                                 tagged_uintlen_t taged_origin) noexcept {
    asserts(!is_complete());
    non_adl_lookup.push_back(non_adl_lookup_data_t{
        .name{name}, .origin{taged_origin}, .time = ++monotonic_timer});
  }

  MJZ_CX_FN void register_name(uinthash_t name,
                               tagged_uintlen_t taged_origin) noexcept {
    asserts(!is_complete());
    overload_sets.push_back(overload_t{
        .name{name}, .origin{taged_origin}, .time = ++monotonic_timer});
  }
  MJZ_CX_FN void register_parent(tagged_uintlen_t taged_scope) noexcept {
    asserts(!is_complete());
    monotonic_timer++;
    parent_scopes.push_back(taged_scope);
  }

  MJZ_CX_FN static auto
  dsu_representative(scope_context_t &scope_context) noexcept {
    auto disjoint_set_union_rep =
        scope_context.scope_node |
        std::views::transform([](scope_node_t &sn) noexcept -> uintlen_t & {
          return sn.representative_scope;
        });
    intlen_t taged_sz = -intlen_t(std::ranges::size(disjoint_set_union_rep));
    graph_ns::disjoint_set_union_t<version_v, decltype(disjoint_set_union_rep)>
        dsu_rp{std::move(disjoint_set_union_rep), taged_sz};
    return dsu_rp;
  }
  MJZ_CX_FN static void register_new_representative_no_complete(
      scope_context_t &scope_context, uintlen_t self_scope,
      uintlen_t representative_scope) noexcept {
    auto dsu_rp = dsu_representative(scope_context);
    uintlen_t parent{dsu_rp.find_and_cache_root(representative_scope)};
    asserts(representative_scope == parent);
    uintlen_t child{dsu_rp.find_and_cache_root(self_scope)};
    asserts(child != parent);
    dsu_rp.set_parent(child, parent);
  }

  MJZ_CX_FN static scope_node_t &scope_of(scope_context_t &scope_context,
                                          uintlen_t self_scope) noexcept {
    return scope_context.scope_node[self_scope];
  }

  MJZ_CX_FN static const scope_node_t &
  scope_of(const scope_context_t &scope_context,
           uintlen_t self_scope) noexcept {
    return scope_context.scope_node[self_scope];
  }
  MJZ_CX_FN static void
  register_new_representative(scope_context_t &scope_context,
                              uintlen_t self_scope,
                              uintlen_t representative_scope) noexcept {
    complete(scope_context, self_scope);
    register_new_representative_no_complete(scope_context, self_scope,
                                            representative_scope);
  }

  MJZ_CX_FN static uintlen_t get_representative(scope_context_t &scope_context,
                                                uintlen_t self_scope) noexcept {
    return dsu_representative(scope_context).find_and_cache_root(self_scope);
  }

  MJZ_CX_FN static uintlen_t establish(scope_context_t &scope_context,
                                       tagged_uintlen_t taged_origin) noexcept {
    uintlen_t index = scope_context.scope_node.size();
    scope_node_t &self_ = scope_context.scope_node.emplace_back();
    self_.representative_scope = index;
    self_.taged_node_origin = taged_origin;
    return index;
  }

  MJZ_CX_FN bool is_complete() const noexcept {
    return monotonic_timer == uintlen_t(-1);
  }
  MJZ_CX_FN static void complete(scope_context_t &scope_context,
                                 uintlen_t self_scope) noexcept {

    scope_node_t &self_ = scope_context.scope_node[self_scope];
    if (self_.is_complete())
      return;
    self_.monotonic_timer = uintlen_t(-1);
    std::ranges::sort(self_.overload_sets, [](const overload_t &l,
                                              const overload_t &r) noexcept {
      return tuple_t{l.name, ~l.time} < tuple_t{r.name, ~r.time};
    });
    std::ranges::sort(self_.non_adl_lookup,
                      [](const non_adl_lookup_data_t &l,
                         const non_adl_lookup_data_t &r) noexcept {
                        return tuple_t{l.name, l.distance, ~l.time} <
                               tuple_t{r.name, r.distance, ~r.time};
                      });
  }

  MJZ_CX_FN auto non_adl_lookup_find(uinthash_t name) const noexcept {
    return std::ranges::equal_range(
        non_adl_lookup, name, std::ranges::less{},
        [](const non_adl_lookup_data_t &l) noexcept { return l.name; });
  }
  MJZ_CX_FN auto overload_sets_find(uinthash_t name) const noexcept {
    return std::ranges::equal_range(
        overload_sets, name, std::ranges::less{},
        [](const overload_t &l) noexcept { return l.name; });
  }
};
struct conext_sensitive_t {};

struct ast_node_context_t {
  uintlen_t parent_scope{uintlen_t(-1)};
  uintlen_t parent_namespace{uintlen_t(-1)};
  uintlen_t parent_match{uintlen_t(-1)};
  uintlen_t parent_loop{uintlen_t(-1)};
  uintlen_t parent_context{uintlen_t(-1)};
  uintlen_t parent_function{uintlen_t(-1)};
  uintlen_t parent_statement{uintlen_t(-1)};
  uintlen_t parent_object{uintlen_t(-1)};
};
//

MJZ_CX_FN uinthash_t identifier_hash_of_ast(
    const scope_context_t &scope_context, uintlen_t nodes_index) noexcept {
  return scope_context
      .hash_of_lex_tokens[scope_context.node_areana[nodes_index].token_index];
}
MJZ_CX_FN str_t
post_parse_dot_of(const scope_context_t &scope_context) noexcept {
  auto scope_graph = graph_ns::make_basic_inv_forest<version_v>(
      scope_context.scope_node |
      std::views::transform([&](const scope_node_t &sn) noexcept {
        return sn.parent_scopes |
               std::views::transform(
                   [&](const scope_node_t::tagged_uintlen_t &t) noexcept {
                     return scope_node_t::decompose_taged(t).first;
                   });
      })

  );
  auto sci = [&](uintlen_t sc) noexcept {
    return scope_context
        .node_areana[scope_node_t::decompose_taged(
                         scope_context.scope_node[sc].taged_node_origin)
                         .first]
        .token_index;
  };

  auto style = format(
      "node [shape=circle, style=filled, "
      "fillcolor=lightblue,fontname=\"Helvetica\"];edge "
      "[color=gray40];"
      "{:s}"_fmt,
      scope_context.scope_node | std::views::transform([&](const scope_node_t
                                                               &sn) noexcept
                                                           -> str_t {
        uintlen_t scope =
            scope_context
                .node_areana[scope_node_t::decompose_taged(sn.taged_node_origin)
                                 .first]
                .token_index;
        auto vto = std::views::transform([&](const auto &l) noexcept {
          str_t name = scope_context.name_of_lex_tkn(
              scope_context
                  .node_areana[scope_node_t::decompose_taged(l.origin).first]
                  .token_index);
          if (name.contains("\""_str)) {
            name = "__SAD__NAME__"_str;
          }
          return name;
        });

        return format(
            " {:s} {:s}"_fmt,
            sn.non_adl_lookup | vto |
                std::views::transform([&](str_t name) noexcept {
                  return format("{} -> \"lookup {}\"\n"_fmt, scope, name);
                }),
            sn.overload_sets | vto |
                std::views::transform([&](str_t name) noexcept {
                  return format("{} -> \"decl {}\" ;\n"_fmt, scope, name);
                }),
            '}');
      }));
  return graph_ns::directed_graph_to_dot_styled(
      scope_graph, std::views::iota(uintlen_t()) | std::views::transform(sci),
      "G"_view, dview_t(style.data(), style.size()));
}

//
MJZ_CX_FN void
conext_sensitive_spec_base_t::visit(scope_context_t &scope_context,
                                    conext_sensitive_t &conext_sensitive,
                                    uintlen_t nodes_index) const noexcept {
  auto [AST_node, ctx, parent_index, parent_ctx, children_ids_] =
      scope_context.context_default(nodes_index);

  if (AST_node.is_identifier()) {
    scope_node_t::scope_of(scope_context, ctx.parent_scope)
        .register_lookup(identifier_hash_of_ast(scope_context, nodes_index),
                         scope_node_t::make_taged(nodes_index, {}));
  }

  return scope_context.context_visit_ids(conext_sensitive, children_ids_);
}

MJZ_CX_FN conext_sensitive_t scope_context_t::root_entry_act() noexcept {
  return {};
}

MJZ_CX_FN void
scope_context_t::root_exit_act(conext_sensitive_t &conext_sensitive) noexcept {
  asserts.ignore_v(conext_sensitive);
}
//
template <keyword_e> struct conext_sensitive_spec_t {};

/////////////////////////////////////////
MJZ_CX_FN uintlen_t visit_scope_opening(scope_context_t &scope_context,
                                        conext_sensitive_t &conext_sensitive,
                                        uintlen_t nodes_index) noexcept {
  auto [AST_node, ctx, parent_index, parent_ctx, children_ids_] =
      scope_context.context_default(nodes_index);

  scope_node_t::scope_of(
      scope_context,
      ctx.parent_scope = scope_node_t::establish(
          scope_context, scope_node_t::make_taged(nodes_index, {})))
      .register_parent(scope_node_t::make_taged(parent_ctx.parent_scope, {}));
  uintlen_t ret = ctx.parent_scope;
  //
  scope_context.context_visit_ids(conext_sensitive, children_ids_);
  //
  scope_node_t::complete(
      scope_context,
      scope_node_t::get_representative(
          scope_context,
          std::exchange(ctx.parent_scope, parent_ctx.parent_scope)));
  return ret;
}

template <>
struct conext_sensitive_spec_t<keyword_e::left_curly_token>
    : conext_sensitive_spec_base_t {
  MJZ_CX_FN void visit(scope_context_t &scope_context,
                       conext_sensitive_t &conext_sensitive,
                       uintlen_t nodes_index) const noexcept override {
    visit_scope_opening(scope_context, conext_sensitive, nodes_index);
  }
};

template <>
struct conext_sensitive_spec_t<keyword_e::eof_token>
    : conext_sensitive_spec_base_t {
  MJZ_CX_FN void visit(scope_context_t &scope_context,
                       conext_sensitive_t &conext_sensitive,
                       uintlen_t nodes_index) const noexcept override {
    auto [AST_node, ctx, parent_index, parent_ctx, children_ids_] =
        scope_context.context_essentials(nodes_index);
    ctx.parent_scope = scope_node_t::establish(
        scope_context, scope_node_t::make_taged(nodes_index, {}));

    //
    scope_context.context_visit_ids(conext_sensitive, children_ids_);
    //
    scope_node_t::complete(
        scope_context,
        scope_node_t::get_representative(
            scope_context, std::exchange(ctx.parent_scope, uintlen_t(-1))));
  }
};

template <>
struct conext_sensitive_spec_t<keyword_e::kw_let_token>
    : conext_sensitive_spec_base_t {
  MJZ_CX_FN void visit(scope_context_t &scope_context,
                       conext_sensitive_t &conext_sensitive,
                       uintlen_t nodes_index) const noexcept override {

    auto [AST_node, ctx, parent_index, parent_ctx, children_ids_] =
        scope_context.context_default(nodes_index);

    ////---//// fix : begin ( the let 's declared name -- the old visitor
    ////---//// expected the bare name as child 0 , the parser gives the
    ////---//// whole init expr : the name was never registered )
    // the declared name : the let 's single child is the INIT
    // EXPRESSION ( let a = 1 -> the assign binary a = 1 ) -- the name
    // is its leading identifier ( the assign 's lhs ) , the same
    // descent the fn params use . the pattern forms ( let (|a,b|) =
    // ... ) r the later work .
    {
      uintlen_t cur = uintlen_t(-1);
      for (uintlen_t id : children_ids_) {
        cur = scope_context.id_areana[id];
        break;
      }
      for (uintlen_t depth{}; depth < 8 && cur != uintlen_t(-1); ++depth) {
        auto &cur_r = scope_context.node_areana[cur];
        if (cur_r.is_identifier()) {
          scope_node_t::scope_of(scope_context, ctx.parent_scope)
              .register_name(identifier_hash_of_ast(scope_context, cur),
                             scope_node_t::make_taged(cur, {}));
          break;
        }
        if (!cur_r.is_lexical() || !cur_r.is_tree()) {
          if (cur_r.is_lexical())
            scope_context.error(
                cur,
                MCC_SAD_ERR("  only 'let id' style is supported till now "));
          break;
        }
        auto kids = parse_output_base_t::children_ids_of(cur_r);
        if (!kids.size())
          break;
        cur = scope_context.id_areana[*kids.begin()];
      }
    }

    scope_context.context_visit_ids(conext_sensitive, children_ids_);

    ////---//// fix : the premature complete ( ) of the enclosing scope
    ////---//// removed here ( the leftover of the let-owns-a-scope
    ////---//// design -- the freeze pushed every later registration past
    ////---//// the sort , the equal-range lookup then missed the tail )
    // the enclosing scope 's owner ( the eof / the block visitor )
    // completes it -- the let used to complete the ENCLOSING scope here (
    // a leftover from the let-owns-a-scope design ) : the premature
    // freeze made every LATER registration land past the sort , the
    // lookup 's equal-range search then missed the unsorted tail ( the
    // draft sema probe caught it : every root-scope lookup read NOT
    // FOUND ) .
  }
};

template <>
struct conext_sensitive_spec_t<keyword_e::kw_fn_token>
    : conext_sensitive_spec_base_t {
  MJZ_CX_FN void visit(scope_context_t &scope_context,
                       conext_sensitive_t &conext_sensitive,
                       uintlen_t nodes_index) const noexcept override {
    auto [AST_node, ctx, parent_index, parent_ctx, children_ids_] =
        scope_context.context_default(nodes_index);

    ////---//// fix : begin ( the fn visitor : the slot walk + the param
    ////---//// decls -- the old scan-loop errored on every non-identifier
    ////---//// child ( the anonymous-fn error storm ) , the params were
    ////---//// never registered as decls )
    // the slot walk : child 0 is the id slot ( the parser ' s fixed
    // 9-slot layout ) -- the none-sentinel = the anonymous fn ( no
    // decl , no error ) , the identifier = the fn 's name , anything
    // else = the only-fn-id-style error . checking the SLOT ( not
    // scanning for the first identifier ) stops the error storm the
    // anonymous fns used to get ( one error per non-identifier child ) .
    uintlen_t slot{};
    std::array<uintlen_t, 16> slot_nodes{};
    for (uintlen_t id : children_ids_) {
      uintlen_t node_i = scope_context.id_areana[id];
      if (slot < slot_nodes.size())
        slot_nodes[slot] = node_i;
      slot++;
      if (slot == 1) {
        auto &decl_name = scope_context.node_areana[node_i];
        if (decl_name.is_identifier()) {
          scope_node_t::scope_of(scope_context, ctx.parent_scope)
              .register_name(identifier_hash_of_ast(scope_context, node_i),
                             scope_node_t::make_taged(node_i, {}));
        } else if (decl_name.is_lexical()) {
          scope_context.error(
              node_i,
              MCC_SAD_ERR("  only 'fn id' style is supported till now "));
        }
      }
    }

    scope_node_t::scope_of(
        scope_context,
        ctx.parent_scope = scope_node_t::establish(
            scope_context, scope_node_t::make_taged(nodes_index, {})))
        .register_parent(scope_node_t::make_taged(parent_ctx.parent_scope, {}));

    // the param names r DECLS of the fn scope ( the draft sema resolves
    // the body 's lookups to them ) : slot 5 is the ( params ) opening ,
    // its statements r the params ( the comma trees r flat , the parser
    // flattens both-associative binaries ) -- each param ' s leading
    // identifier ( the identifier itself , or the a:i32 decl 's lhs )
    // gets registered
    if (5 < slot && 5 < slot_nodes.size()) {
      auto &params_open = scope_context.node_areana[slot_nodes[5]];
      if (params_open.state == keyword_e::left_paren_token) {
        for (uintlen_t pid :
             parse_output_base_t::children_ids_of(params_open)) {
          uintlen_t stmt = scope_context.id_areana[pid];
          auto &stmt_r = scope_context.node_areana[stmt];
          // the comma statement : the flat operands r the params
          std::vector<uintlen_t> params_list{};
          if (stmt_r.state == keyword_e::comma_token) {
            for (uintlen_t cid : parse_output_base_t::children_ids_of(stmt_r))
              params_list.push_back(scope_context.id_areana[cid]);
          } else {
            params_list.push_back(stmt);
          }
          for (uintlen_t param : params_list) {
            // the leading identifier descent ( a:i32 -> a )
            uintlen_t cur = param;
            for (uintlen_t depth{}; depth < 8; ++depth) {
              auto &cur_r = scope_context.node_areana[cur];
              if (cur_r.is_identifier()) {
                scope_node_t::scope_of(scope_context, ctx.parent_scope)
                    .register_name(identifier_hash_of_ast(scope_context, cur),
                                   scope_node_t::make_taged(cur, {}));
                break;
              }
              auto kids = parse_output_base_t::children_ids_of(cur_r);
              if (!kids.size())
                break;
              cur = scope_context.id_areana[*kids.begin()];
            }
          }
        }
      }
    }
    ////---//// fix : end

    //
    scope_context.context_visit_ids(conext_sensitive, children_ids_);
    //
    scope_node_t::complete(
        scope_context,
        scope_node_t::get_representative(
            scope_context,
            std::exchange(ctx.parent_scope, parent_ctx.parent_scope)));
  }
};

}; // namespace mcc::parser_ns
#endif // MJZ_MCC_SRC_PARSER_PRATT_CONTEXT_FILE_