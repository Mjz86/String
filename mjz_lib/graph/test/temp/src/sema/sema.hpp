
#ifndef MJZ_MCC_SRC_SEMA_sema_FILE_
#define MJZ_MCC_SRC_SEMA_sema_FILE_
#include "comptime.hpp"
#include "scope.hpp"

namespace mcc::sema_ns {

// THE DRAFT SEMA ( the author 's f55ad87 ask : write a sema thingy as
// draft ) : the first milestone of sema/events.md -- the non-ADL name
// lookup resolver over the context pass 's scope graph .
//
// the author 's 9fbf9a7 correction : SEMA IS NOT A PASS , IT IS A LOOP
// OF DAG RESOLUTION ( per stated.hpp 's states ) . this resolver is ONE
// resolution round 's body -- the wave loop ( the defuse of
// sema/events.md ) wraps it once the lookups can go PENDING ( the edge
// requests ) : a lookup that hits an incomplete node emits the edge ,
// the round ends , the graph re-runs , the next round resolves it .
// the current scope trees r fully built at parse end so one round
// resolves everything -- the loop degenerates to this body for now .
//
// every identifier the context pass visited became a lookup row in its
// enclosing scope ; this round resolves each row ( found / not found /
// ambiguous ) with the two-distance rule ( the spec : the representation
// distance + the search distance , lexicographically compared ) + fills
// the result fields the rows already carry ( result_scope + distance +
// first_result_index ) .
//
// the DRAFT gaps ( honest , documented ) :
// - the representative-distance counts the distinct representatives on
//   the WALK : exact for the current scope trees ( single parents ) ,
//   the shortest-path approximation once using/inheritance make DAGs .
// - the equal-representative-set tie refinement ( the spec 's ambiguous
//   case ) is a TODO -- the ( rep , search ) tie with different rows is
//   implemented .
// - the =: shadow barrier does not split the let scope yet ( the let
//   visitor registers the name before the init : the init sees the new
//   name , the spec wants the outer one -- the scope-splitting is the
//   context pass 's next step ) .
// THE NAME FILL ( the 1f891b5 + acb735e split ) : the parser 's context
// pass builds the SCOPE TOPOLOGY + the per-node MEMBERSHIP (
// node_context ) -- THIS walk , the sema 's own task , fills the NAMES :
// every identifier a LOOKUP row of its scope ( the membership the pass
// recorded ) , the let / fn / param DECLS ( the leading-identifier
// descent ) , + the two name diagnostics . the registration order
// reproduces the old single-walk visitors ( the fn name -> the params
// -> the children ) so the own-scope TIME filter keeps its source-order
// semantics ( a decl is visible to the lookups that follow it ) .
struct scope_names_filler_t {
  parser_ns::scope_context_t &sc;
  uintlen_t depth{};

  // the membership the pass recorded : the scope this node lives in .
  // the scope-OWNER nodes ( fn / curly / eof ) RESTORE their ctx to the
  // enclosing after their subtree ( the exchange pattern ) -- their OWN
  // row reads the enclosing , their CHILDREN 's rows read the owned
  // scope ( recorded at visit time ) . the guard skips the subtrees the
  // pass 's depth guard never reached ( ctx = the -1 default )
  MJZ_CX_FN uintlen_t ctx_scope(uintlen_t n_i) const noexcept {
    uintlen_t s = sc.node_context[n_i].parent_scope;
    if (s == uintlen_t(-1) || sc.scope_node.size() <= s)
      return uintlen_t(-1);
    return s;
  }
  MJZ_CX_FN void visit_ids(auto &&ids) noexcept {
    for (uintlen_t id : ids)
      visit(sc.id_areana[id]);
  }
  // the leading-identifier descent ( let a = 1 -> the assign 's lhs ,
  // a:i32 -> a ) . TWO flavors ( the pinned behavior ) : the LET descent
  // ERRORS on a non-identifier leaf ( " only 'let id' style " ) , the
  // PARAM descent silently skips ( the ` fn print ( ... ) ; ` forward
  // decl -- the ellipsis literal is a leaf , no error , no decl )
  MJZ_CX_FN void descend_name(uintlen_t cur, uintlen_t scope,
                              bool let_style) noexcept {
    for (uintlen_t d{}; d < 8 && cur != uintlen_t(-1); ++d) {
      const parser_ns::AST_node_t &cur_r = sc.node_areana[cur];
      if (cur_r.is_identifier()) {
        parser_ns::scope_node_t::scope_of(sc, scope).register_name(
            parser_ns::identifier_hash_of_ast(sc, cur),
            parser_ns::scope_node_t::make_taged(cur, {}));
        return;
      }
      if (!cur_r.is_lexical() || !cur_r.is_tree()) {
        if (let_style && cur_r.is_lexical())
          sc.error(cur,
                   MCC_SAD_ERR("  only 'let id' style is supported till now "));
        return;
      }
      auto kids = parser_ns::parse_output_base_t::children_ids_of(cur_r);
      if (!kids.size())
        return;
      cur = sc.id_areana[*kids.begin()];
    }
  }
  MJZ_CX_FN void visit(uintlen_t n_i) noexcept {
    if (512u < ++depth) {
      --depth;
      return;
    }
    uintlen_t s = ctx_scope(n_i);
    if (s == uintlen_t(-1)) {
      --depth;
      return;
    }
    const parser_ns::AST_node_t &n = sc.node_areana[n_i];
    if (n.is_identifier())
      parser_ns::scope_node_t::scope_of(sc, s).register_lookup(
          parser_ns::identifier_hash_of_ast(sc, n_i),
          parser_ns::scope_node_t::make_taged(n_i, {}));
    switch (n.state) {
    case lexer_ns::keyword_e::kw_let_token: {
      // the let 's own ctx = its enclosing scope : the name decl + the
      // init 's lookups both land there
      auto kids = parser_ns::parse_output_base_t::children_ids_of(n);
      for (uintlen_t id : kids) {
        descend_name(sc.id_areana[id], s, true);
        break;
      }
      visit_ids(kids);
      break;
    }
    case lexer_ns::keyword_e::kw_fn_token: {
      // the fn 's own ctx = the ENCLOSING ( the visitor restored it ) :
      // the name declares there . the params + the body read their OWN
      // ctx rows ( the fn scope -- recorded at visit time )
      auto kids = parser_ns::parse_output_base_t::children_ids_of(n);
      uintlen_t slot{};
      std::array<uintlen_t, 16> slot_nodes{};
      for (uintlen_t id : kids) {
        uintlen_t node_i = sc.id_areana[id];
        if (slot < slot_nodes.size())
          slot_nodes[slot] = node_i;
        slot++;
        if (slot == 1) {
          const parser_ns::AST_node_t &decl_name = sc.node_areana[node_i];
          if (decl_name.is_identifier()) {
            parser_ns::scope_node_t::scope_of(sc, s).register_name(
                parser_ns::identifier_hash_of_ast(sc, node_i),
                parser_ns::scope_node_t::make_taged(node_i, {}));
          } else if (decl_name.is_lexical()) {
            sc.error(
                node_i,
                MCC_SAD_ERR("  only 'fn id' style is supported till now "));
          }
        }
      }
      // the params r DECLS of the fn scope : slot 5 's statements , the
      // comma trees flat , each param ' s leading identifier -- the
      // statement 's own ctx IS the fn scope
      if (5 < slot && 5 < slot_nodes.size()) {
        const parser_ns::AST_node_t &params_open =
            sc.node_areana[slot_nodes[5]];
        if (params_open.state == lexer_ns::keyword_e::left_paren_token) {
          for (uintlen_t pid :
               parser_ns::parse_output_base_t::children_ids_of(params_open)) {
            uintlen_t stmt = sc.id_areana[pid];
            uintlen_t p_scope = ctx_scope(stmt);
            if (p_scope == uintlen_t(-1))
              continue;
            const parser_ns::AST_node_t &stmt_r = sc.node_areana[stmt];
            if (stmt_r.state == lexer_ns::keyword_e::comma_token) {
              for (uintlen_t cid :
                   parser_ns::parse_output_base_t::children_ids_of(stmt_r))
                descend_name(sc.id_areana[cid], p_scope, false);
            } else {
              descend_name(stmt, p_scope, false);
            }
          }
        }
      }
      // the children : every identifier a LOOKUP row ( their own ctx =
      // the fn scope : the name , the params , the types , the body )
      visit_ids(kids);
      break;
    }
    default:
      // the plain nodes + the blocks : the children 's own ctx rows r
      // the membership ( the block 's children = the block scope )
      visit_ids(parser_ns::parse_output_base_t::children_ids_of(n));
      break;
    }
    --depth;
  }
  MJZ_CX_FN void fill() noexcept {
    // the root : the eof 's children -- their own ctx rows = scope 0
    uintlen_t root_i = sc.node_areana.size() - 1;
    visit_ids(parser_ns::parse_output_base_t::children_ids_of(
        sc.node_areana[root_i]));
    // THE COMPLETE EPILOGUE ( the acb735e split 's other half ) : the
    // pass leaves the scopes OPEN ( the fill registers on open scopes ,
    // the timers stay honest ) -- the completes + the sorts happen
    // HERE , after the names , in the graph lib 's topological order (
    // the ancestors first : the same wave order the sema round rides )
    std::vector<std::vector<uintlen_t>> children(sc.scope_node.size());
    for (uintlen_t scope_i{}; scope_i < sc.scope_node.size(); ++scope_i)
      for (auto parent : sc.scope_node[scope_i].parent_scopes)
        children[parser_ns::scope_node_t::decompose_taged(parent).first]
            .push_back(scope_i);
    auto forest = mjz::graph_ns::make_basic_forest(children);
    auto [order, waves] =
        mjz::graph_ns::calculate_acyclic_graph_topological_sort_components(
            forest);
    for (uintlen_t scope_i : order)
      if (!sc.scope_node[scope_i].is_complete())
        parser_ns::scope_node_t::complete(sc, scope_i);
    for (uintlen_t scope_i{}; scope_i < sc.scope_node.size(); ++scope_i)
      if (!sc.scope_node[scope_i].is_complete())
        parser_ns::scope_node_t::complete(sc, scope_i);
  }
};

// the entry : the runner calls this once after the context pass ( under
// the post_parse || semantic_analize flags ) -- the names r the sema 's
MJZ_CX_FN void fill_scope_names(parser_ns::scope_context_t &sc) noexcept {
  asserts(sc.node_context.size(),
          "fill_scope_names needs the context pass ( post_parse )");
  scope_names_filler_t{sc}.fill();
}

struct sema_round_t {
  parser_ns::scope_context_t &sc;

  // THE BUILTIN UNIVERSE ( the author 's 88958a0 + be541e9 asks ) : the
  // manually-inserted PARENT of the root scope -- the global decls ( the
  // types + the io builtins ) . the user 's forward decls ( 64c9056 :
  // `fn print(...);` ) still work ( a root row sits closer than the
  // builtin parent ) , but the builtins resolve through the SAME
  // two-distance walk as everything else -- no special casing inside
  // resolve ( ) , the builtin scope is just another parent .
  uintlen_t builtin_scope{uintlen_t(-1)};

  static constexpr uintlen_t builtin_universe_count_v = 11;
  MJZ_CX_FN static str_t builtin_name_at(uintlen_t i) noexcept {
    switch (i) {
    case 0:
      return "i8"_str;
    case 1:
      return "i16"_str;
    case 2:
      return "i32"_str;
    case 3:
      return "i64"_str;
    case 4:
      return "u32"_str;
    case 5:
      return "u64"_str;
    case 6:
      return "f32"_str;
    case 7:
      return "f64"_str;
    case 8:
      return "str"_str;
    case 9:
      return "print"_str;
    case 10:
      return "input"_str;
    default:
      return str_t{};
    }
  }
  MJZ_CX_FN static str_t builtin_name_of(uinthash_t h) noexcept {
    for (uintlen_t i{}; i < builtin_universe_count_v; ++i) {
      str_t name = builtin_name_at(i);
      if (hash_of_bytes(name) == h)
        return name;
    }
    return str_t{};
  }
  MJZ_CX_FN void install_builtin_universe() noexcept {
    // establish : the synthetic scope , the implicit origin
    builtin_scope = parser_ns::scope_node_t::establish(
        sc, parser_ns::scope_node_t::make_taged(
                0, parser_ns::scope_node_t::visibility_tag_e::implicit_v));
    parser_ns::scope_node_t &bs = sc.scope_node[builtin_scope];
    for (uintlen_t i{}; i < builtin_universe_count_v; ++i)
      bs.register_name(
          hash_of_bytes(builtin_name_at(i)),
          parser_ns::scope_node_t::make_taged(
              0, parser_ns::scope_node_t::visibility_tag_e::implicit_v));
    // the complete sorts the rows ( the equal_range walk ) BEFORE any
    // earlier scope 's lookup walks into it
    parser_ns::scope_node_t::complete(sc, builtin_scope);
    // the manually-inserted parent of the ROOT ( the direct push : the
    // root may already be complete , the parent list is live )
    sc.scope_node[0].parent_scopes.push_back(
        parser_ns::scope_node_t::make_taged(
            builtin_scope,
            parser_ns::scope_node_t::visibility_tag_e::implicit_v));
  }
  // the row name : the builtin rows carry hashes only ( the synthetic
  // scope has no nodes ) , the real rows read the origin node
  MJZ_CX_FN str_t
  decl_name_of(uintlen_t scope_i,
               const parser_ns::scope_node_t::overload_t &row) const noexcept {
    if (scope_i == builtin_scope)
      return builtin_name_of(row.name);
    return name_of(parser_ns::scope_node_t::decompose_taged(row.origin).first);
  }

  MJZ_CX_FN str_t name_of(uintlen_t node_i) const noexcept {
    return sc.name_of_lex_tkn(sc.node_areana[node_i].token_index);
  }
  MJZ_CX_FN lexer_ns::line_t line_of(uintlen_t node_i) const noexcept {
    uintlen_t tok_i = sc.node_areana[node_i].token_index;
    return tok_i < sc.lex_tokens.size() ? sc.lex_tokens[tok_i].expr.line
                                        : lexer_ns::line_t{};
  }
  MJZ_CX_FN void diagnose(uintlen_t node_i, str_t &&msg) noexcept {
    lexer_ns::line_t line_ = line_of(node_i);
    sc.errors.push_back(lexer_ns::merr_t{.err{std::move(msg)},
                                         .loc{.section = line_.content,
                                              .smallsec = line_.content,
                                              .line_index = line_.index,
                                              .line_count = line_.count,
                                              .file = sc.file}});
  }

  // the BFS queue element : the scope + the two distances ( the
  // representation distance counts the DISTINCT representatives , the
  // search distance counts the scopes )
  struct walk_node_t {
    uintlen_t scope{};
    uintlen_t rep{};
    uintlen_t search{};
  };
  struct candidate_t {
    uintlen_t scope{};
    uintlen_t rep{};
    uintlen_t search{};
    uintlen_t row_index{};
  };

  MJZ_CX_FN void
  resolve(uintlen_t scope_i,
          parser_ns::scope_node_t::non_adl_lookup_data_t &look) noexcept {
    // the unresolved sentinel : uintlen_t ( -1 ) -- scope 0 ( the root )
    // is a VALID result , the row 's zero default cannot mean not-found
    look.result_scope = uintlen_t(-1);
    look.first_result_index = uintlen_t(-1);
    std::vector<walk_node_t> queue{walk_node_t{scope_i}};
    std::vector<candidate_t> candidates{};
    for (uintlen_t qi{}; qi < queue.size(); ++qi) {
      walk_node_t w = queue[qi];
      const parser_ns::scope_node_t &node = sc.scope_node[w.scope];
      // the row search : the sorted overload_sets equal-range
      auto rows = node.overload_sets_find(look.name);
      for (uintlen_t row_i =
               uintlen_t(rows.begin() - node.overload_sets.begin());
           row_i != uintlen_t(rows.end() - node.overload_sets.begin());
           ++row_i) {
        const parser_ns::scope_node_t::overload_t &row =
            node.overload_sets[row_i];
        // the own-scope time filter : only the decls BEFORE the lookup
        // r visible ( the spec2 rule : " u is not defined until the
        // evaluation of =: at ... " )
        if (w.scope == scope_i && !(row.time < look.time))
          continue;
        candidates.push_back(candidate_t{w.scope, w.rep, w.search + 1, row_i});
      }
      // the parent walk ( the registration order = determinism )
      for (auto parent : node.parent_scopes) {
        uintlen_t p_i = parser_ns::scope_node_t::decompose_taged(parent).first;
        bool seen{};
        for (walk_node_t &q : queue)
          seen |= q.scope == p_i;
        if (seen)
          continue;
        uint32_t prep = parser_ns::scope_node_t::get_representative(sc, p_i);
        uint32_t crep =
            parser_ns::scope_node_t::get_representative(sc, w.scope);
        queue.push_back(
            walk_node_t{p_i, w.rep + uintlen_t(prep != crep), w.search + 1});
      }
    }
    // the winner : the lexicographic ( rep distance , search distance )
    // min ; the tie with a different row = the ambiguous case
    bool found{};
    candidate_t winner{};
    bool ambiguous{};
    for (candidate_t &cand : candidates) {
      bool better = cand.rep < winner.rep ||
                    (cand.rep == winner.rep && cand.search < winner.search);
      if (!found || better) {
        found = true;
        ambiguous = false;
        winner = cand;
      } else if (cand.rep == winner.rep && cand.search == winner.search &&
                 cand.row_index != winner.row_index) {
        ambiguous = true;
      }
    }
    if (found && !ambiguous) {
      look.result_scope = winner.scope;
      look.distance = tuple_t<uintlen_t, uintlen_t>{winner.rep, winner.search};
      look.first_result_index = winner.row_index;
    }
    if (ambiguous) {
      diagnose(look.origin.first,
               format(" name is ambiguous : {} candidates at equal distance "
                      "({}, {})"_fmt,
                      candidates.size(), winner.rep, winner.search));
    } else if (!found && sc.semantic_analize) {
      diagnose(look.origin.first,
               str_t(" name was not found in any visible scope "_str));
    }
  }

  MJZ_CX_FN str_t run() noexcept {
    // the builtin universe first ( the manually-inserted parent of the
    // root ) : the round below resolves through it like any parent
    install_builtin_universe();
    // THE GRAPH-LIB WIRING ( the e282476 ask : use my graph lib in here )
    // : the resolution order rides the author 's toposort -- the scope
    // graph 's children CSR -> make_basic_forest ( his lib ) ->
    // calculate_acyclic_graph_topological_sort_components ( his Kahn ,
    // the events.md wave model verbatim ) : wave 0 = the builtin
    // universe ( no parents ) , wave 1 = the root , then each nesting
    // level -- ancestors complete + resolve BEFORE the scopes that walk
    // into them . the report loop stays index-ordered ( the output is
    // unchanged ) , only the ORDER of the completes + resolutions is
    // his scheduler 's now
    uintlen_t wave_count{};
    {
      std::vector<std::vector<uintlen_t>> children(sc.scope_node.size());
      for (uintlen_t scope_i{}; scope_i < sc.scope_node.size(); ++scope_i)
        for (auto parent : sc.scope_node[scope_i].parent_scopes)
          children[parser_ns::scope_node_t::decompose_taged(parent).first]
              .push_back(scope_i);
      auto forest = mjz::graph_ns::make_basic_forest(children);
      auto [order, waves] =
          mjz::graph_ns::calculate_acyclic_graph_topological_sort_components(
              forest);
      wave_count = waves;
      for (uintlen_t scope_i : order) {
        parser_ns::scope_node_t &scope = sc.scope_node[scope_i];
        if (!scope.is_complete())
          parser_ns::scope_node_t::complete(sc, scope_i);
      }
    }
    // the round : resolve every lookup row of every scope , the report
    // first , the diagnostics above
    str_t report{};
    uintlen_t found{}, not_found{};
    for (uintlen_t scope_i{}; scope_i < sc.scope_node.size(); ++scope_i) {
      parser_ns::scope_node_t &scope = sc.scope_node[scope_i];
      for (auto &look : scope.non_adl_lookup) {
        resolve(scope_i, look);
        if (look.result_scope == uintlen_t(-1))
          not_found++;
        else
          found++;
      }
    }
    formatln_to(report, "[sema] {} lookups : {} found , {} not found"_fmt,
                found + not_found, found, not_found);
    formatln_to(report, "[sema] {} waves ( the graph lib 's toposort )"_fmt,
                wave_count);
    // THE COMPTIME ROUND ( the dcde111 ask ) : the turing-complete sema
    // draft -- the interpreter over the # calls , the memo + the cycle
    // detection . the differential : this line vs run.txt ( gcc )
    formatln_to(report, "{}"_fmt, comptime_round(sc));
    for (uintlen_t scope_i{}; scope_i < sc.scope_node.size(); ++scope_i) {
      parser_ns::scope_node_t &scope = sc.scope_node[scope_i];
      uintlen_t origin_node =
          parser_ns::scope_node_t::decompose_taged(scope.taged_node_origin)
              .first;
      if (scope_i == builtin_scope)
        formatln_to(report,
                    " scope {} ( the builtin universe ) : {} decls , {} "
                    "lookups"_fmt,
                    scope_i, scope.overload_sets.size(),
                    scope.non_adl_lookup.size());
      else
        formatln_to(report, " scope {} ( line {} ) : {} decls , {} lookups"_fmt,
                    scope_i, line_of(origin_node).index,
                    scope.overload_sets.size(), scope.non_adl_lookup.size());
      for (auto &decl : scope.overload_sets)
        formatln_to(report, "  decl {} ( time {} )"_fmt,
                    decl_name_of(scope_i, decl), decl.time);
      for (auto &parent : scope.parent_scopes)
        formatln_to(report, "  parent scope {}"_fmt,
                    parser_ns::scope_node_t::decompose_taged(parent).first);
      for (auto &look : scope.non_adl_lookup) {
        str_t name = name_of(look.origin.first);
        if (look.result_scope == uintlen_t(-1)) {
          formatln_to(report, "  lookup {} ( line {} ) : NOT FOUND"_fmt, name,
                      line_of(look.origin.first).index);
          continue;
        }
        parser_ns::scope_node_t &res = sc.scope_node[look.result_scope];
        if (look.first_result_index >= res.overload_sets.size()) {
          formatln_to(report, "  lookup {} ( line {} ) : AMBIGUOUS"_fmt, name,
                      line_of(look.origin.first).index);
          continue;
        }
        formatln_to(report,
                    "  lookup {} ( line {} ) : found {} @ scope {} "_fmt, name,
                    line_of(look.origin.first).index,
                    decl_name_of(look.result_scope,
                                 res.overload_sets[look.first_result_index]),
                    look.result_scope);
      }
    }
    return report;
  }
};
}; // namespace mcc::sema_ns

#endif // MJZ_MCC_SRC_SEMA_sema_FILE_
